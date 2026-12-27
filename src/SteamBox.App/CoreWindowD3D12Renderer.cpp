#include "CoreWindowD3D12Renderer.h"
#include "DiagnosticLog.h"

#include <Windows.h>
#include <limits>

using namespace winrt;
using namespace Windows::UI::Core;

namespace steambox::graphics
{
    CoreWindowD3D12Renderer::~CoreWindowD3D12Renderer()
    {
        Reset();
    }

    bool CoreWindowD3D12Renderer::Initialize(CoreWindow const& window) noexcept
    {
        Reset();
        if (!window)
        {
            m_lastError = E_INVALIDARG;
            return false;
        }

        com_ptr<IDXGIFactory2> factory;
        m_lastError = CreateDXGIFactory2(0, __uuidof(IDXGIFactory2), factory.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        // D3D12 devices do not expose IDXGIDevice. Enumerate DXGI adapters
        // directly and create the D3D12 device on the first usable hardware adapter.
        for (UINT adapterIndex = 0; ; ++adapterIndex)
        {
            com_ptr<IDXGIAdapter1> adapter;
            const HRESULT enumResult = factory->EnumAdapters1(adapterIndex, adapter.put());
            if (enumResult == DXGI_ERROR_NOT_FOUND)
                break;
            if (FAILED(enumResult))
            {
                m_lastError = enumResult;
                Reset();
                return false;
            }

            DXGI_ADAPTER_DESC1 adapterDesc{};
            m_lastError = adapter->GetDesc1(&adapterDesc);
            if (FAILED(m_lastError))
            {
                Reset();
                return false;
            }
            if ((adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0)
                continue;

            m_lastError = D3D12CreateDevice(adapter.get(), D3D_FEATURE_LEVEL_11_0,
                __uuidof(ID3D12Device), m_device.put_void());
            if (SUCCEEDED(m_lastError))
                break;
        }

        if (!m_device)
        {
            // Let DXGI choose its default adapter as a final fallback.
            m_lastError = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0,
                __uuidof(ID3D12Device), m_device.put_void());
        }
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        D3D12_COMMAND_QUEUE_DESC queueDesc{};
        queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
        queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        m_lastError = m_device->CreateCommandQueue(&queueDesc,
            __uuidof(ID3D12CommandQueue), m_queue.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        DXGI_SWAP_CHAIN_DESC1 swapDesc{};
        swapDesc.Width = 0;
        swapDesc.Height = 0;
        swapDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        swapDesc.Stereo = FALSE;
        swapDesc.SampleDesc.Count = 1;
        swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapDesc.BufferCount = FrameCount;
        swapDesc.Scaling = DXGI_SCALING_STRETCH;
        swapDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        swapDesc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

        com_ptr<IDXGISwapChain1> swapChain;
        m_lastError = factory->CreateSwapChainForCoreWindow(m_queue.get(),
            get_unknown(window), &swapDesc, nullptr, swapChain.put());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }
        m_lastError = swapChain->QueryInterface(__uuidof(IDXGISwapChain3),
            m_swapChain.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heapDesc.NumDescriptors = FrameCount;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        m_lastError = m_device->CreateDescriptorHeap(&heapDesc,
            __uuidof(ID3D12DescriptorHeap), m_rtvHeap.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }
        m_rtvDescriptorSize = m_device->GetDescriptorHandleIncrementSize(
            D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        for (auto& frame : m_frames)
        {
            m_lastError = m_device->CreateCommandAllocator(
                D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator),
                frame.allocator.put_void());
            if (FAILED(m_lastError))
            {
                Reset();
                return false;
            }
        }

        m_lastError = m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
            m_frames[0].allocator.get(), nullptr, __uuidof(ID3D12GraphicsCommandList),
            m_commandList.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }
        m_lastError = m_commandList->Close();
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }

        m_lastError = m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE,
            __uuidof(ID3D12Fence), m_fence.put_void());
        if (FAILED(m_lastError))
        {
            steambox::diagnostics::Error(L"Graphics initialization step", m_lastError);
            Reset();
            return false;
        }
        m_fenceEvent = CreateEventExW(nullptr, nullptr, 0, EVENT_ALL_ACCESS);
        if (!m_fenceEvent)
        {
            m_lastError = HRESULT_FROM_WIN32(GetLastError());
            Reset();
            return false;
        }

        if (!CreateRenderTargets())
        {
            steambox::diagnostics::Error(L"D3D12 render target creation", m_lastError);
            Reset();
            return false;
        }

        m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
        return true;
    }

    bool CoreWindowD3D12Renderer::CreateRenderTargets() noexcept
    {
        if (!m_device || !m_swapChain || !m_rtvHeap)
        {
            m_lastError = E_FAIL;
            return false;
        }

        auto handle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
        for (UINT i = 0; i < FrameCount; ++i)
        {
            m_frames[i].backBuffer = nullptr;
            m_lastError = m_swapChain->GetBuffer(i, __uuidof(ID3D12Resource),
                m_frames[i].backBuffer.put_void());
            if (FAILED(m_lastError))
                return false;

            m_device->CreateRenderTargetView(m_frames[i].backBuffer.get(),
                nullptr, handle);
            handle.ptr += m_rtvDescriptorSize;
        }
        return true;
    }

    bool CoreWindowD3D12Renderer::WaitForFrame(Frame& frame) noexcept
    {
        if (!m_fence || frame.fenceValue == 0 ||
            m_fence->GetCompletedValue() >= frame.fenceValue)
            return true;

        m_lastError = m_fence->SetEventOnCompletion(frame.fenceValue, m_fenceEvent);
        if (FAILED(m_lastError))
            return false;
        const DWORD waitResult = WaitForSingleObjectEx(m_fenceEvent, INFINITE, FALSE);
        if (waitResult != WAIT_OBJECT_0)
        {
            m_lastError = HRESULT_FROM_WIN32(GetLastError());
            return false;
        }
        return true;
    }

    bool CoreWindowD3D12Renderer::WaitForGpu() noexcept
    {
        if (!m_queue || !m_fence)
            return true;

        const UINT64 value = m_nextFenceValue++;
        m_lastError = m_queue->Signal(m_fence.get(), value);
        if (FAILED(m_lastError))
            return false;
        m_lastError = m_fence->SetEventOnCompletion(value, m_fenceEvent);
        if (FAILED(m_lastError))
            return false;
        const DWORD waitResult = WaitForSingleObjectEx(m_fenceEvent, INFINITE, FALSE);
        if (waitResult != WAIT_OBJECT_0)
        {
            m_lastError = HRESULT_FROM_WIN32(GetLastError());
            return false;
        }
        return true;
    }

    bool CoreWindowD3D12Renderer::Resize() noexcept
    {
        if (!m_swapChain)
        {
            m_lastError = E_FAIL;
            return false;
        }
        if (!WaitForGpu())
            return false;

        for (auto& frame : m_frames)
            frame.backBuffer = nullptr;

        m_lastError = m_swapChain->ResizeBuffers(FrameCount, 0, 0,
            DXGI_FORMAT_UNKNOWN, 0);
        if (FAILED(m_lastError))
            return false;

        if (!CreateRenderTargets())
            return false;
        m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
        return true;
    }

    bool CoreWindowD3D12Renderer::Render() noexcept
    {
        if (!m_swapChain || !m_queue || !m_commandList || !m_rtvHeap ||
            !m_fence || !m_frames[0].backBuffer || !m_frames[1].backBuffer)
        {
            m_lastError = E_FAIL;
            return false;
        }

        m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
        Frame& frame = m_frames[m_frameIndex];
        if (!WaitForFrame(frame))
            return false;

        m_lastError = frame.allocator->Reset();
        if (FAILED(m_lastError))
            return false;
        m_lastError = m_commandList->Reset(frame.allocator.get(), nullptr);
        if (FAILED(m_lastError))
            return false;

        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = frame.backBuffer.get();
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        m_commandList->ResourceBarrier(1, &barrier);

        auto rtv = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
        rtv.ptr += static_cast<SIZE_T>(m_frameIndex) * m_rtvDescriptorSize;
        m_commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

        D3D12_RESOURCE_DESC backBufferDesc = frame.backBuffer->GetDesc();
        if (backBufferDesc.Width == 0 || backBufferDesc.Height == 0 ||
            backBufferDesc.Width > static_cast<UINT64>((std::numeric_limits<LONG>::max)()) ||
            backBufferDesc.Height > static_cast<UINT64>((std::numeric_limits<LONG>::max)()))
        {
            m_lastError = E_INVALIDARG;
            return false;
        }

        D3D12_VIEWPORT viewport{};
        viewport.Width = static_cast<FLOAT>(backBufferDesc.Width);
        viewport.Height = static_cast<FLOAT>(backBufferDesc.Height);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        D3D12_RECT scissor{ 0, 0, static_cast<LONG>(backBufferDesc.Width),
            static_cast<LONG>(backBufferDesc.Height) };
        m_commandList->RSSetViewports(1, &viewport);
        m_commandList->RSSetScissorRects(1, &scissor);
        constexpr FLOAT background[4]{ 0.025f, 0.035f, 0.055f, 1.0f };
        m_commandList->ClearRenderTargetView(rtv, background, 0, nullptr);

        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        m_commandList->ResourceBarrier(1, &barrier);

        m_lastError = m_commandList->Close();
        if (FAILED(m_lastError))
            return false;

        ID3D12CommandList* lists[]{ m_commandList.get() };
        m_queue->ExecuteCommandLists(1, lists);
        // Signal completion for this allocator before Present so the frame's
        // resources remain tracked even if presentation reports device loss.
        frame.fenceValue = m_nextFenceValue++;
        m_lastError = m_queue->Signal(m_fence.get(), frame.fenceValue);
        if (FAILED(m_lastError))
            return false;

        m_lastError = m_swapChain->Present(1, 0);
        return SUCCEEDED(m_lastError);
    }

    void CoreWindowD3D12Renderer::Reset() noexcept
    {
        if (m_queue && m_fence && m_fenceEvent)
            WaitForGpu();

        for (auto& frame : m_frames)
        {
            frame.backBuffer = nullptr;
            frame.allocator = nullptr;
            frame.fenceValue = 0;
        }
        m_commandList = nullptr;
        m_rtvHeap = nullptr;
        m_swapChain = nullptr;
        m_queue = nullptr;
        m_fence = nullptr;
        m_device = nullptr;
        if (m_fenceEvent)
        {
            CloseHandle(m_fenceEvent);
            m_fenceEvent = nullptr;
        }
        m_frameIndex = 0;
        m_nextFenceValue = 1;
    }
}
