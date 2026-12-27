#pragma once

#include <Windows.h>
#include <cstddef>
#include <cstdint>
#include <string>

namespace steambox::jit
{
    // Owns one W^X JIT code region: writable while emitting, executable after Seal().
    // Xbox/UWP may deny executable memory. Call IsSupported() and handle failure.
    class JitMemory final
    {
    public:
        JitMemory() noexcept = default;
        ~JitMemory() noexcept;

        JitMemory(JitMemory const&) = delete;
        JitMemory& operator=(JitMemory const&) = delete;

        JitMemory(JitMemory&& other) noexcept;
        JitMemory& operator=(JitMemory&& other) noexcept;

        static bool IsSupported(std::wstring* reason = nullptr) noexcept;

        bool Create(std::size_t capacity, std::wstring* error = nullptr) noexcept;
        bool Write(std::size_t offset, void const* source, std::size_t length,
                   std::wstring* error = nullptr) noexcept;
        bool Seal(std::wstring* error = nullptr) noexcept;
        void Reset() noexcept;

        void* Data() const noexcept { return m_memory; }
        std::size_t Size() const noexcept { return m_capacity; }
        bool IsSealed() const noexcept { return m_sealed; }

    private:
        void* m_memory{ nullptr };
        std::size_t m_capacity{ 0 };
        bool m_sealed{ false };
    };
}
