#include "Graphics.h"

#include <cstring>
#include <stdexcept>

Graphics::Graphics(HWND hWnd, int width, int height)
{
    // Core DirectX 11 Initialization
    if (!InitializeDeviceAndSwapChain(hWnd, width, height))
    {
        throw std::runtime_error("Failed to create DX11 Device and SwapChain.");
    }

    if (!InitializeRenderTarget())
    {
        throw std::runtime_error("Failed to initialize render target.");
    }

    if (!InitializeDepthStencil(width, height))
    {
        throw std::runtime_error("Failed to initialize depth stencil.");
    }

    InitializeViewport(width, height);
}

ID3D11Device& Graphics::GetDevice() const
{
    return *m_device.Get();
}

ID3D11DeviceContext& Graphics::GetDeviceContext() const
{
    return *m_deviceContext.Get();
}

void Graphics::BindBackBuffer(bool enableDepth)
{
    m_deviceContext->OMSetRenderTargets(
        1,
        m_renderTargetView.GetAddressOf(),
        enableDepth ? m_depthStencilView.Get() : nullptr
    );

    if (enableDepth)
    {
        m_deviceContext->OMSetDepthStencilState(
            m_depthStencilState.Get(),
            0
        );
    }
}

bool Graphics::InitializeDeviceAndSwapChain(HWND hWnd, int width, int height)
{
    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount = 1;
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hWnd;
    scd.SampleDesc.Count = 1;
    scd.SampleDesc.Quality = 0;
    scd.Windowed = TRUE;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        &scd,
        m_swapChain.GetAddressOf(),
        m_device.GetAddressOf(),
        nullptr,
        m_deviceContext.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Graphics::InitializeRenderTarget()
{
    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;

    HRESULT hr = m_swapChain->GetBuffer(
        0,
        __uuidof(ID3D11Texture2D),
        reinterpret_cast<void**>(backBuffer.GetAddressOf())
    );

    if (FAILED(hr))
    {
        return false;
    }

    hr = m_device->CreateRenderTargetView(
        backBuffer.Get(),
        nullptr,
        m_renderTargetView.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Graphics::InitializeDepthStencil(int width, int height)
{
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    HRESULT hr = m_device->CreateTexture2D(&depthDesc, nullptr, m_depthStencilBuffer.GetAddressOf());

    if (FAILED(hr))
    {
        return false;
    }

    hr = m_device->CreateDepthStencilView(m_depthStencilBuffer.Get(), nullptr, m_depthStencilView.GetAddressOf());

    if (FAILED(hr))
    {
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC dsDesc = {};
    dsDesc.DepthEnable = TRUE;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dsDesc.DepthFunc = D3D11_COMPARISON_LESS;
    dsDesc.StencilEnable = FALSE;

    hr = m_device->CreateDepthStencilState(&dsDesc, m_depthStencilState.GetAddressOf());

    return SUCCEEDED(hr);
}

void Graphics::InitializeViewport(int width, int height)
{
    D3D11_VIEWPORT vp = {};

    vp.Width = static_cast<float>(width);
    vp.Height = static_cast<float>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;

    m_deviceContext->RSSetViewports(1, &vp);
}

void Graphics::BeginFrame(float r, float g, float b)
{
    float color[4] = { r, g, b, 1.0f };
    m_deviceContext->ClearRenderTargetView(m_renderTargetView.Get(), color);
    m_deviceContext->ClearDepthStencilView(m_depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

void Graphics::EndFrame()
{
    m_swapChain->Present(1, 0);
}
