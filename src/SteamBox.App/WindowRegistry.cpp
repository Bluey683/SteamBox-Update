#include "WindowRegistry.h"

#include <limits>
#include <utility>
#include <cstdint>

namespace steambox::win32
{
    std::uintptr_t WindowRegistry::HandleKey(HWND window) noexcept
    {
        return reinterpret_cast<std::uintptr_t>(window);
    }

    HWND WindowRegistry::CreateVirtualWindow(RECT const& bounds,
        std::wstring className, std::wstring title, HWND parent) noexcept
    {
        if (bounds.right < bounds.left || bounds.bottom < bounds.top)
            return nullptr;

        try
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_nextId > ((std::numeric_limits<std::uintptr_t>::max)() >> 4))
                return nullptr;

            // Reserve low bits so a virtual handle is non-null and distinguishable.
            const auto key = (static_cast<std::uintptr_t>(m_nextId++) << 4) | 1u;
            Entry entry{};
            entry.bounds = bounds;
            entry.className = std::move(className);
            entry.title = std::move(title);
            entry.parent = parent;
            entry.visible = false;
            m_windows.emplace(key, std::move(entry));
            return reinterpret_cast<HWND>(key);
        }
        catch (...)
        {
            return nullptr;
        }
    }

    bool WindowRegistry::DestroyVirtualWindow(HWND window) noexcept
    {
        if (!window) return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_windows.erase(HandleKey(window)) == 1;
    }

    bool WindowRegistry::ShowVirtualWindow(HWND window, bool visible) noexcept
    {
        if (!window) return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_windows.find(HandleKey(window));
        if (it == m_windows.end()) return false;
        it->second.visible = visible;
        return true;
    }

    bool WindowRegistry::IsVirtualWindow(HWND window) const noexcept
    {
        if (!window) return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_windows.find(HandleKey(window)) != m_windows.end();
    }

    bool WindowRegistry::GetVirtualClientRect(HWND window, RECT* rect) const noexcept
    {
        if (!window || !rect) return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_windows.find(HandleKey(window));
        if (it == m_windows.end()) return false;
        const auto width = static_cast<std::int64_t>(it->second.bounds.right) -
            static_cast<std::int64_t>(it->second.bounds.left);
        const auto height = static_cast<std::int64_t>(it->second.bounds.bottom) -
            static_cast<std::int64_t>(it->second.bounds.top);
        if (width > (std::numeric_limits<LONG>::max)() ||
            height > (std::numeric_limits<LONG>::max)())
            return false;
        *rect = RECT{ 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
        return true;
    }

    bool WindowRegistry::GetVirtualWindowRect(HWND window, RECT* rect) const noexcept
    {
        if (!window || !rect) return false;
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_windows.find(HandleKey(window));
        if (it == m_windows.end()) return false;
        *rect = it->second.bounds;
        return true;
    }

    std::size_t WindowRegistry::Count() const noexcept
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_windows.size();
    }
}
