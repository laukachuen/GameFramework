#include "Graphics.h"
#include "Texture.h"
#include "Mesh.h"
#include "Shader.h"
#include "Camera.h"
#include "Transform.h"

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

    // Hardware Rendering Resources
    if (!InitializeObjectConstantBuffer())
    {
        throw std::runtime_error("Failed to initialize object constant buffer.");
    }

    if (!InitializeLightConstantBuffer())
    {
        throw std::runtime_error("Failed to initialize light constant buffer.");
    }

    if (!InitializeCameraConstantBuffer())
    {
        throw std::runtime_error("Failed to initialize camera constant buffer.");
    }

    if (!InitializeSamplerState())
    {
        throw std::runtime_error("Failed to initialize sampler state.");
    }
}

// GPU Hardware Rendering
bool Graphics::InitializeObjectConstantBuffer()
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(ObjectConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = m_device->CreateBuffer(
        &bd,
        nullptr,
        m_objectConstantBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Graphics::InitializeLightConstantBuffer()
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(LightConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = m_device->CreateBuffer(
        &bd,
        nullptr,
        m_lightConstantBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Graphics::InitializeCameraConstantBuffer()
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(CameraConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = m_device->CreateBuffer(
        &bd,
        nullptr,
        m_cameraConstantBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Graphics::InitializeSamplerState()
{
    D3D11_SAMPLER_DESC sampDesc = {};

    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;

    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;

    sampDesc.MinLOD = 0.0f;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

    HRESULT hr = m_device->CreateSamplerState(&sampDesc, m_geometrySamplerState.GetAddressOf());

    return SUCCEEDED(hr);
}

void Graphics::DrawGeometry(const Mesh& mesh, const Texture& texture, const Shader& shader, const Transform& transform)
{
    ObjectConstantBuffer cb = {};
    DirectX::XMMATRIX world = transform.GetWorldMatrix();

    DirectX::XMMATRIX normalMatrix = DirectX::XMMatrixTranspose(DirectX::XMMatrixInverse(nullptr, world));

    DirectX::XMStoreFloat4x4(&cb.world, world);
    DirectX::XMStoreFloat4x4(&cb.normalMatrix, normalMatrix);

    // Upload object data
    D3D11_MAPPED_SUBRESOURCE mappedResource = {};
    HRESULT hr = m_deviceContext->Map(
        m_objectConstantBuffer.Get(), 
        0, 
        D3D11_MAP_WRITE_DISCARD, 
        0, 
        &mappedResource
    );

    if (FAILED(hr))
    {
        return;
    }

    std::memcpy(mappedResource.pData, &cb, sizeof(cb));

    m_deviceContext->Unmap(m_objectConstantBuffer.Get(), 0);

    // Set up Input Assembler
    mesh.Bind(*m_deviceContext.Get());
    m_deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Bind shader resources
    shader.Bind(*m_deviceContext.Get());    
    
    m_deviceContext->VSSetConstantBuffers(0, 1, m_objectConstantBuffer.GetAddressOf());
    m_deviceContext->PSSetConstantBuffers(0, 1, m_objectConstantBuffer.GetAddressOf());

    texture.Bind(*m_deviceContext.Get());
    m_deviceContext->PSSetSamplers(0, 1, m_geometrySamplerState.GetAddressOf());

    // Draw indexed geometry
    m_deviceContext->DrawIndexed(mesh.GetIndexCount(), 0, 0);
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

void Graphics::SetDirectionalLight(const DirectionalLight& light)
{
    LightConstantBuffer data = {};
    data.directionToLight = light.directionToLight;
    data.intensity = light.intensity;
    data.color = light.color;

    // Upload light data
    D3D11_MAPPED_SUBRESOURCE mapped = {};

    HRESULT hr = m_deviceContext->Map(
        m_lightConstantBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mapped
    );

    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to map light constant buffer.");
    }

    memcpy(mapped.pData, &data, sizeof(data));

    m_deviceContext->Unmap(m_lightConstantBuffer.Get(), 0);

    // Bind light constant buffer
    m_deviceContext->PSSetConstantBuffers(
        1,
        1,
        m_lightConstantBuffer.GetAddressOf()
    );
}

void Graphics::SetCamera(const Camera& camera)
{
    CameraConstantBuffer data = {};

    DirectX::XMMATRIX view = camera.GetViewMatrix();
    DirectX::XMMATRIX projection = camera.GetProjectionMatrix();
    DirectX::XMMATRIX viewProjection = view * projection;

    DirectX::XMStoreFloat4x4(&data.viewProjection, viewProjection);

    const DirectX::XMFLOAT3 position = camera.GetPosition();

    data.cameraPosition = DirectX::XMFLOAT4(
        position.x,
        position.y,
        position.z,
        1.0f
    );

    // Upload camera data
    D3D11_MAPPED_SUBRESOURCE mapped = {};

    HRESULT hr = m_deviceContext->Map(
        m_cameraConstantBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mapped
    );

    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to map camera constant buffer.");
    }

    std::memcpy(mapped.pData, &data, sizeof(data));

    m_deviceContext->Unmap(m_cameraConstantBuffer.Get(), 0);

    // Bind camera constant buffer
    m_deviceContext->VSSetConstantBuffers(
        2, 1, m_cameraConstantBuffer.GetAddressOf()
    );

    m_deviceContext->PSSetConstantBuffers(
        2, 1, m_cameraConstantBuffer.GetAddressOf()
    );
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
    // Clear depth stencil buffer
    m_deviceContext->ClearDepthStencilView(m_depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}

void Graphics::EndFrame()
{
    m_swapChain->Present(1, 0); // V-Sync enabled
}
