#pragma once

#include <Windows.h>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

namespace steambox::win32
{
    // Virtual HWND values are opaque guest handles. They are never passed to
    // USER32 and do not create independent desktop windows.
    class WindowRegistry final
    {
    public:
        HWND CreateVirtualWindow(RECT const& bounds, std::wstring className = {},
            std::wstring title = {}, HWND parent = nullptr) noexcept;
        bool DestroyVirtualWindow(HWND window) noexcept;
        bool ShowVirtualWindow(HWND window, bool visible) noexcept;
        bool IsVirtualWindow(HWND window) const noexcept;
        bool GetVirtualClientRect(HWND window, RECT* rect) const noexcept;
        bool GetVirtualWindowRect(HWND window, RECT* rect) const noexcept;
        std::size_t Count() const noexcept;

    private:
        struct Entry
        {
            RECT bounds{};
            std::wstring className;
            std::wstring title;
            HWND parent{};
            bool visible{};
        };

        static std::uintptr_t HandleKey(HWND window) noexcept;
        mutable std::mutex m_mutex;
        std::unordered_map<std::uintptr_t, Entry> m_windows;
        std::uint64_t m_nextId{ 1 };
    };
}
