#pragma once

#include <Windows.h>
#include <dxgi1_4.h>
#include <winrt/base.h>
#include <string>

namespace steambox::diagnostics
{
    struct PerformanceSnapshot
    {
        double processCpuPercent{};
        UINT64 gpuLocalUsageBytes{};
        UINT64 gpuLocalBudgetBytes{};
        UINT64 gpuNonLocalUsageBytes{};
        UINT64 gpuNonLocalBudgetBytes{};
        bool cpuValid{};
        bool gpuMemoryValid{};
        std::wstring gpuAdapterName;
    };

    // Reports real host-process CPU time and DXGI GPU memory accounting.
    // GPU memory usage is not the same as GPU engine utilization.
    class PerformanceMonitor final
    {
    public:
        bool Initialize() noexcept;
        bool Sample(PerformanceSnapshot& snapshot) noexcept;
        void Reset() noexcept;

    private:
        bool SampleCpu(double& percent) noexcept;
        bool SampleGpuMemory(PerformanceSnapshot& snapshot) noexcept;

        ULONGLONG m_lastWallMs{};
        UINT64 m_lastCpu100ns{};
        DWORD m_processorCount{ 1 };
        bool m_cpuPrimed{};

        winrt::com_ptr<IDXGIAdapter3> m_adapter;
        std::wstring m_adapterName;
    };
}
