#include "PerformanceMonitor.h"
#include "DiagnosticLog.h"

#include <dxgi1_2.h>
#include <algorithm>
#include <cwchar>

namespace steambox::diagnostics
{
    namespace
    {
        UINT64 FileTimeValue(FILETIME const& value) noexcept
        {
            ULARGE_INTEGER result{};
            result.LowPart = value.dwLowDateTime;
            result.HighPart = value.dwHighDateTime;
            return result.QuadPart;
        }
    }

    bool PerformanceMonitor::Initialize() noexcept
    {
        Reset();

        SYSTEM_INFO systemInfo{};
        GetSystemInfo(&systemInfo);
        m_processorCount = (std::max)(1u, static_cast<unsigned int>(systemInfo.dwNumberOfProcessors));

        winrt::com_ptr<IDXGIFactory1> factory;
        HRESULT hr = CreateDXGIFactory1(__uuidof(IDXGIFactory1), factory.put_void());
        if (FAILED(hr))
        {
            Error(L"CreateDXGIFactory1 for GPU telemetry", hr);
            return false;
        }

        for (UINT index = 0;; ++index)
        {
            winrt::com_ptr<IDXGIAdapter1> candidate;
            hr = factory->EnumAdapters1(index, candidate.put());
            if (hr == DXGI_ERROR_NOT_FOUND)
                break;
            if (FAILED(hr))
                continue;

            DXGI_ADAPTER_DESC1 desc{};
            if (FAILED(candidate->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
                continue;

            winrt::com_ptr<IDXGIAdapter3> adapter3;
            if (FAILED(candidate->QueryInterface(__uuidof(IDXGIAdapter3), adapter3.put_void())))
                continue;

            m_adapter = adapter3;
            try { m_adapterName = desc.Description; }
            catch (...) { m_adapterName.clear(); }
            break;
        }

        if (!m_adapter)
            Info(L"GPU memory telemetry unavailable: no hardware IDXGIAdapter3 was found.");
        else
            Info(L"GPU memory telemetry initialized from the hardware DXGI adapter.");
        return true;
    }

    bool PerformanceMonitor::SampleCpu(double& percent) noexcept
    {
        FILETIME creation{}, exit{}, kernel{}, user{};
        if (!GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user))
            return false;

        const UINT64 cpu100ns = FileTimeValue(kernel) + FileTimeValue(user);
        const ULONGLONG wallMs = GetTickCount64();

        if (!m_cpuPrimed)
        {
            m_lastCpu100ns = cpu100ns;
            m_lastWallMs = wallMs;
            m_cpuPrimed = true;
            return false;
        }

        const ULONGLONG elapsedMs = wallMs - m_lastWallMs;
        const UINT64 elapsedCpu = cpu100ns - m_lastCpu100ns;
        m_lastCpu100ns = cpu100ns;
        m_lastWallMs = wallMs;
        if (elapsedMs == 0)
            return false;

        const double wall100ns = static_cast<double>(elapsedMs) * 10000.0;
        percent = (static_cast<double>(elapsedCpu) / wall100ns) *
            100.0 / static_cast<double>(m_processorCount);
        percent = (std::clamp)(percent, 0.0, 100.0);
        return true;
    }

    bool PerformanceMonitor::SampleGpuMemory(PerformanceSnapshot& snapshot) noexcept
    {
        if (!m_adapter)
            return false;

        DXGI_QUERY_VIDEO_MEMORY_INFO local{};
        DXGI_QUERY_VIDEO_MEMORY_INFO nonLocal{};
        const HRESULT localHr = m_adapter->QueryVideoMemoryInfo(
            0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local);
        const HRESULT nonLocalHr = m_adapter->QueryVideoMemoryInfo(
            0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &nonLocal);
        if (FAILED(localHr))
            return false;

        snapshot.gpuLocalUsageBytes = local.CurrentUsage;
        snapshot.gpuLocalBudgetBytes = local.Budget;
        if (SUCCEEDED(nonLocalHr))
        {
            snapshot.gpuNonLocalUsageBytes = nonLocal.CurrentUsage;
            snapshot.gpuNonLocalBudgetBytes = nonLocal.Budget;
        }
        snapshot.gpuAdapterName = m_adapterName;
        return true;
    }

    bool PerformanceMonitor::Sample(PerformanceSnapshot& snapshot) noexcept
    {
        snapshot = {};
        snapshot.cpuValid = SampleCpu(snapshot.processCpuPercent);
        snapshot.gpuMemoryValid = SampleGpuMemory(snapshot);
        return snapshot.cpuValid || snapshot.gpuMemoryValid;
    }

    void PerformanceMonitor::Reset() noexcept
    {
        m_adapter = nullptr;
        m_adapterName.clear();
        m_cpuPrimed = false;
        m_lastWallMs = 0;
        m_lastCpu100ns = 0;
        m_processorCount = 1;
    }
}
