#include "JitRuntime.h"

#include <cstring>
#include <utility>

namespace steambox::jit
{
    namespace
    {
        void SetError(std::wstring* output, wchar_t const* message)
        {
            if (output) *output = message;
        }

        void SetWin32Error(std::wstring* output, wchar_t const* operation)
        {
            if (!output) return;
            *output = operation;
            *output += L" failed (Win32 error ";
            *output += std::to_wstring(GetLastError());
            *output += L"). Executable memory may be restricted by Xbox/UWP.";
        }
    }

    JitMemory::~JitMemory() noexcept { Reset(); }

    JitMemory::JitMemory(JitMemory&& other) noexcept
        : m_memory(std::exchange(other.m_memory, nullptr)),
          m_capacity(std::exchange(other.m_capacity, 0)),
          m_sealed(std::exchange(other.m_sealed, false))
    {
    }

    JitMemory& JitMemory::operator=(JitMemory&& other) noexcept
    {
        if (this != &other)
        {
            Reset();
            m_memory = std::exchange(other.m_memory, nullptr);
            m_capacity = std::exchange(other.m_capacity, 0);
            m_sealed = std::exchange(other.m_sealed, false);
        }
        return *this;
    }

    bool JitMemory::IsSupported(std::wstring* reason) noexcept
    {
        JitMemory probe;
        if (!probe.Create(4096, reason)) return false;
        if (!probe.Seal(reason)) return false;
        return true;
    }

    bool JitMemory::Create(std::size_t capacity, std::wstring* error) noexcept
    {
        if (error) error->clear();
        Reset();

        if (capacity == 0)
        {
            SetError(error, L"JIT memory size must be greater than zero.");
            return false;
        }

        m_memory = VirtualAlloc(nullptr, capacity, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (!m_memory)
        {
            SetWin32Error(error, L"VirtualAlloc");
            return false;
        }

        m_capacity = capacity;
        return true;
    }

    bool JitMemory::Write(std::size_t offset, void const* source, std::size_t length,
                          std::wstring* error) noexcept
    {
        if (error) error->clear();
        if (!m_memory || m_sealed || !source || offset > m_capacity ||
            length > (m_capacity - offset))
        {
            SetError(error, L"Invalid JIT write: region missing, sealed, or range invalid.");
            return false;
        }

        std::memcpy(static_cast<std::uint8_t*>(m_memory) + offset, source, length);
        return true;
    }

    bool JitMemory::Seal(std::wstring* error) noexcept
    {
        if (error) error->clear();
        if (!m_memory)
        {
            SetError(error, L"No JIT memory region has been allocated.");
            return false;
        }
        if (m_sealed) return true;

        DWORD previousProtection = 0;
        if (!VirtualProtect(m_memory, m_capacity, PAGE_EXECUTE_READ, &previousProtection))
        {
            SetWin32Error(error, L"VirtualProtect(PAGE_EXECUTE_READ)");
            return false;
        }

        if (!FlushInstructionCache(GetCurrentProcess(), m_memory, m_capacity))
        {
            SetWin32Error(error, L"FlushInstructionCache");
            Reset();
            return false;
        }

        m_sealed = true;
        return true;
    }

    void JitMemory::Reset() noexcept
    {
        if (m_memory) VirtualFree(m_memory, 0, MEM_RELEASE);
        m_memory = nullptr;
        m_capacity = 0;
        m_sealed = false;
    }
}
