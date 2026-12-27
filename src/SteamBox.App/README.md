# SteamBox UWP App

Initial native UWP application entry point for Xbox.

- C++/WinRT
- `IFrameworkViewSource` / `IFrameworkView`
- `CoreWindow` event loop
- No XAML, WinUI, WPF, or Windows Desktop target

## Build status

This is an experimental application shell. A complete compile, package/signing flow, and Xbox runtime test are still outstanding. Generate the manifest logo assets with tools/package/GenerateAssets.ps1 before packaging.

The app activates a CoreWindow, renders a D3D11 shell menu with an FPS counter, polls the first connected Xbox Gamepad for D-pad/A navigation, initializes the Xbox-local UserProfile, and samples host performance diagnostics. The menu is only a shell: game library and Steam launching are not connected.

## JIT memory foundation

The app now includes `JitRuntime.h/.cpp`, a small W^X executable-memory manager for
native JIT backends:

- Allocates writable memory with `VirtualAlloc(PAGE_READWRITE)`.
- Emits/copies code while the region is writable.
- Seals the region as read + execute with `VirtualProtect(PAGE_EXECUTE_READ)`.
- Flushes the instruction cache before the region is marked executable.
- Provides `JitMemory::IsSupported()` so the app can detect a platform denial and
  fall back instead of assuming JIT is available.

This is only the memory-management foundation. It does not include a bytecode compiler,
CPU emulator, x86 translator, or game launcher integration. Xbox/UWP policy and runtime
mitigations may reject executable-memory transitions; this code does not bypass them.
A real Xbox build and runtime test are still required.

## x86 instruction decoding

The project now includes `X86Decoder.h/.cpp` and compiles the decoder into the UWP app. The initial conservative subset recognizes NOP, RET, INT3, MOV register-immediate, PUSH/POP register, relative CALL/JMP, and short/near conditional branches. Unknown instructions are rejected rather than guessed. This is a decoder foundation only: it does not yet translate or execute x86 code, resolve branches, emulate Win32 APIs, or provide a complete x86/x64 compatibility layer. A real Xbox build and runtime validation are still required.

## PE32 and PE32+ detection

The UWP app now includes `PEImageInfo.h/.cpp`. `steambox::pe::InspectImage()` validates the DOS/PE signatures and optional-header bounds, then identifies PE32 (`0x010B`) or PE32+ (`0x020B`) and reports the COFF machine type (x86, x64, ARM, ARM64, or unknown). This is header inspection only: it does not load, execute, or translate a PE image. Format and machine architecture are checked separately; detecting PE32/PE32+ does not imply that every architecture can run on Xbox.

## PE section table and RVA mapping

The PE parser now also records the section count, section-table offset, SizeOfImage,
and SizeOfHeaders. It validates that the section table and each section's raw-data
range fit inside the supplied file buffer.

- GetSectionInfo() reads a section name, virtual address/size, raw offset/size,
  and characteristics.
- RvaToFileOffset() maps an RVA to bytes actually present in the file, including
  header RVAs. It rejects RVAs that refer only to zero-filled virtual data.

These routines are for inspection and validation only. They do not map sections into
memory, apply relocations, resolve imports, run TLS callbacks, or execute the image.

## PE image layout builder

The app now includes PEImageLayout.h/.cpp. BuildImageLayout() copies validated PE headers
and section raw bytes into a caller-owned buffer sized to SizeOfImage, leaving virtual
zero-fill areas cleared. It rejects out-of-range and overlapping section layouts before
writing. The destination remains ordinary data memory: this does not apply relocations,
resolve imports, set executable page permissions, invoke TLS callbacks, or start a PE.
It is a layout-building stage only, and still requires build and Xbox runtime testing.

## PE import table inspection

PEImports.h/.cpp now inspect the PE import directory for both PE32 and PE32+. The API
can enumerate imported DLL names and imported functions by name or ordinal, including
hint values. It validates directory bounds and maps import/name RVAs through the existing
section parser. This is metadata inspection only: it does not load DLLs, resolve symbols,
patch the Import Address Table, or bypass the Xbox UWP AppContainer. A missing import or
unsupported DLL will need an explicit compatibility shim in a later stage.

## PE base relocation support

PERelocations.h/.cpp adds ApplyBaseRelocations() for an image already laid out in a
caller-owned data buffer. InspectImage() now records the preferred image base and the
Base Relocation data-directory location. The relocation pass supports PE32 HIGHLOW
(type 3), PE32+ DIR64 (type 10), and skips ABSOLUTE padding entries. It validates every
block and target before changing the image, rejects unsupported relocation types, and
prevents relocation targets from overwriting the relocation directory itself.

This does not allocate executable memory, load imports, invoke TLS callbacks, or start
the PE. Images without a relocation directory cannot be rebased by this helper. The
code remains uncompiled and untested on Xbox; UWP restrictions still apply.

## PE import resolver and IAT

PEImportResolver.h/.cpp adds ResolveImports(). It reads import descriptors and thunk
entries from the original PE file, asks a runtime-supplied callback to resolve each
requested API, then stages and patches the Import Address Table in the laid-out image.
The callback is the allowlist boundary: it should return only guest-callable thunk
addresses implemented by SteamBox. Resolution is all-or-nothing; if a module or API is
not supported, the function fails without applying staged IAT patches. PE32 addresses
must fit in 32 bits; PE32+ uses 64-bit entries.

This does not call LoadLibrary/GetProcAddress, load arbitrary DLLs, or make missing
Win32 APIs available on Xbox. SteamBox still needs concrete API shims, ABI adaptation,
and actual Xbox testing. The module is not yet compiled or runtime-validated.


## Xbox shell integration

- `App.cpp` starts UserProfile initialization asynchronously from the app load event.
- The helper at `tools/user-profile/UserProfile.cpp` creates the profile folders inside the app's writable LocalFolder and configures process environment variables.
- D-pad Up/Down changes the selected shell entry; A logs the selected action.
- The D3D11 backend draws the shell menu. The optional D3D12 fallback currently clears and presents a background only.
- Build and package preparation instructions are maintained in the repository-root `BUILD.md`.
