# SteamBox graphics and input runtime payloads

This directory is reserved for optional, x64, Xbox/UWP-compatible runtime binaries.
The repository does not vendor third-party binaries yet. The app's runtime inventory
checks these exact package-relative paths and logs whether each file was included.

Expected layout:

- `Runtime/Mesa3D/`: `opengl32.dll`, `libgallium_wgl.dll`, `libglapi.dll`,
  `z-1.dll`, `dxil.dll`, and the VC runtime DLLs required by the selected Mesa build.
- `Runtime/GLFW/glfw.dll`: a GLFW build with a real UWP/CoreWindow platform backend.
- `Runtime/SDL2/SDL2.dll`: an SDL2 build configured for the Windows Store/UWP target.
- `Runtime/SDL3/SDL3.dll`: an SDL3 build configured for the Windows Store/UWP target.

## Important status

The current code only inventories these files. It does not load them, create an
OpenGL context, or connect GLFW/SDL input and window events to CoreWindow yet.
A DLL must be built for x64 UWP and its transitive dependencies must also be packaged.
A desktop Win32 DLL copied into this folder is not a valid substitute.

Mesa must come from a UWP-compatible build and must be validated against the Xbox
D3D11/D3D12 driver and shader capabilities. GLFW needs a CoreWindow backend; upstream
desktop Win32 window creation cannot be assumed to work in the Xbox AppContainer.
SDL2 and SDL3 need separate UWP builds/adapters; they are not interchangeable DLLs.

Vulkan DZN/Dozen is deliberately excluded from this configuration at the user's
request because it is not currently a working target for this Xbox setup.

Third-party binaries must retain their original licenses and notices. Do not download
or package arbitrary DLLs at build time; add reviewed, pinned x64 UWP builds and their
license files explicitly.
