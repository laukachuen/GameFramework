#include "Graphics.h"
#include <iostream>
#include "Color.h"
#include <DirectXTex.h>

Graphics::Graphics(HWND hWnd, int width, int height, const std::wstring& shaderDirectory)
    : m_shaderDirectory(shaderDirectory), m_screenBuffer(std::make_unique<ScreenBuffer>(width, height))
{
    // =========================================================================
    // 1. Core DX11 Initialization (Device, Context, SwapChain, RTV)
    // =========================================================================

    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount = 1;                                    // Double buffering
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;     // Standard 32-bit color
    scd.BufferDesc.RefreshRate.Numerator = 60;
    scd.BufferDesc.RefreshRate.Denominator = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hWnd;
    scd.SampleDesc.Count = 1;                               // No multi-sampling
    scd.SampleDesc.Quality = 0;
    scd.Windowed = TRUE;

    // Create Device, Device Context, and Swap Chain using ComPtr addresses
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

    if (FAILED(hr))
    {
        MessageBox(hWnd, L"Failed to create DX11 Device and SwapChain.", L"Error", MB_OK);
        return;
    }

    // Get the back buffer from the swap chain
    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(backBuffer.GetAddressOf()));

    // Create Render Target View
    m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, m_renderTargetView.GetAddressOf());

    // Depth Stencil
    if (!InitializeDepthStencil(width, height))
    {
        MessageBox(hWnd, L"Failed to initialize depth stencil.", L"Error", MB_OK);
        return;
    }

    // Set up the Viewport
    D3D11_VIEWPORT vp = {};
    vp.Width = static_cast<float>(width);
    vp.Height = static_cast<float>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    m_deviceContext->RSSetViewports(1, &vp);

    // =========================================================================
    // 2. Initialize Shaders and Full-Screen Quad Pipeline
    // =========================================================================
    if (!InitializeShaders())
    {
        MessageBox(hWnd, L"Failed to initialize HLSL shaders.", L"Error", MB_OK);
    }

    if (!InitializeQuad())
    {
        MessageBox(hWnd, L"Failed to initialize fullscreen quad vertex buffer.", L"Error", MB_OK);
    }

    // GPU
    if (!InitializeHardwareShaders())
    {
        MessageBox(hWnd, L"Failed to initialize hardware shaders.", L"Error", MB_OK);
    }

    if (!InitializeGeometry())
    {
        MessageBox(hWnd, L"Failed to initialize geometry buffers.", L"Error", MB_OK);
    }

    if (!InitializeConstantBuffer())
    {
        MessageBox(hWnd, L"Failed to initialize constant buffer.", L"Error", MB_OK);
    }

    if (!InitializeTexture())
    {
        MessageBox(hWnd, L"Failed to initialize texture.", L"Error", MB_OK);

        return;
    }

    if (!InitializeSamplerState())
    {
        MessageBox(hWnd, L"Failed to initialize sampler state.", L"Error", MB_OK);

        return;
    }

    // =========================================================================
    // 3. Create Dynamic Texture for CPU Screen Buffer
    // =========================================================================
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = width;
    texDesc.Height = height;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;     // Match uint32_t ARGB format
    texDesc.SampleDesc.Count = 1;
    texDesc.SampleDesc.Quality = 0;
    texDesc.Usage = D3D11_USAGE_DYNAMIC;             // Allows CPU to overwrite memory every frame
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    texDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE; // Grants write access to CPU
    texDesc.MiscFlags = 0;

    m_device->CreateTexture2D(&texDesc, nullptr, m_dynamicTexture.GetAddressOf());
    m_device->CreateShaderResourceView(m_dynamicTexture.Get(), nullptr, m_textureSRV.GetAddressOf());

    // =========================================================================
    // 4. Create Texture Sampler State (Retro Pixel Filtering)
    // =========================================================================
    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT; // Point filtering keeps pixels crisp/sharp for retro look
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampDesc.MinLOD = 0;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

    m_device->CreateSamplerState(&sampDesc, m_samplerState.GetAddressOf());
}

bool Graphics::InitializeShaders()
{
    const std::wstring shaderPath = m_shaderDirectory + L"BufferShaders.hlsl";

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    // Compile Vertex Shader from file at runtime
    HRESULT hr = D3DCompileFromFile(
        shaderPath.c_str(), nullptr, nullptr,
        "VS_Main", "vs_5_0", 0, 0, vsBlob.GetAddressOf(), errorBlob.GetAddressOf()
    );
    if (FAILED(hr))
    {
        return false;
    }

    // Compile Pixel Shader from file at runtime
    hr = D3DCompileFromFile(
        shaderPath.c_str(), nullptr, nullptr,
        "PS_Main", "ps_5_0", 0, 0, psBlob.GetAddressOf(), errorBlob.GetAddressOf()
    );
    if (FAILED(hr))
    {
        return false;
    }

    // Create shader objects using ComPtr
    m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, m_bufferVertexShader.GetAddressOf());
    m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, m_bufferPixelShader.GetAddressOf());

    // Define input layout required for the fullscreen quad geometry
    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    m_device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), m_bufferInputLayout.GetAddressOf());

    return true;
}

bool Graphics::InitializeQuad()
{
    // Quad coordinates spanning across entire Normalized Device Coordinates (NDC: -1 to 1)
    BufferVertex vertices[] =
    {
        // Position (X, Y, Z, W)           // UV Coordinates (U, V)
        { -1.0f,  1.0f, 0.0f, 1.0f,        0.0f, 0.0f }, // Top-Left
        {  1.0f,  1.0f, 0.0f, 1.0f,        1.0f, 0.0f }, // Top-Right
        { -1.0f, -1.0f, 0.0f, 1.0f,        0.0f, 1.0f }, // Bottom-Left
        {  1.0f, -1.0f, 0.0f, 1.0f,        1.0f, 1.0f }  // Bottom-Right
    };

    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(vertices);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices;

    HRESULT hr = m_device->CreateBuffer(&bd, &initData, m_bufferVertexBuffer.GetAddressOf());
    return SUCCEEDED(hr);
}

// GPU Hardware Rendering
bool Graphics::InitializeHardwareShaders()
{
    const std::wstring shaderPath = m_shaderDirectory + L"TriangleShaders.hlsl";

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    // Compile Vertex Shader
    HRESULT hr = D3DCompileFromFile(
        shaderPath.c_str(), nullptr, nullptr,
        "VS_Main", "vs_5_0", 0, 0, vsBlob.GetAddressOf(), errorBlob.GetAddressOf()
    );
    if (FAILED(hr))
    {
        return false;
    }

    // Compile Pixel Shader
    hr = D3DCompileFromFile(
        shaderPath.c_str(), nullptr, nullptr,
        "PS_Main", "ps_5_0", 0, 0, psBlob.GetAddressOf(), errorBlob.ReleaseAndGetAddressOf()
    );
    if (FAILED(hr))
    {
        return false;
    }

    // Create Vertex Shader
    hr = m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, m_vertexShader.GetAddressOf());

    if (FAILED(hr))
    {
        return false;
    }

    // Create Pixel Shader
    hr = m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, m_pixelShader.GetAddressOf());

    if (FAILED(hr))
    {
        return false;
    }

    // Define input layout for hardware rendering
    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",    0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    hr = m_device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), m_inputLayout.GetAddressOf());

    return SUCCEEDED(hr);
}

bool Graphics::InitializeGeometry()
{
    const Vertex vertices[] =
    {
        // Front face (Z = -0.5)
        { -0.5f,  0.5f, -0.5f,  0.0f, 0.0f }, // 0
        {  0.5f,  0.5f, -0.5f,  1.0f, 0.0f }, // 1
        { -0.5f, -0.5f, -0.5f,  0.0f, 1.0f }, // 2
        {  0.5f, -0.5f, -0.5f,  1.0f, 1.0f }, // 3

        // Back face (Z = +0.5)
        {  0.5f,  0.5f,  0.5f,  0.0f, 0.0f }, // 4
        { -0.5f,  0.5f,  0.5f,  1.0f, 0.0f }, // 5
        {  0.5f, -0.5f,  0.5f,  0.0f, 1.0f }, // 6
        { -0.5f, -0.5f,  0.5f,  1.0f, 1.0f }, // 7

        // Left face (X = -0.5)
        { -0.5f,  0.5f,  0.5f,  0.0f, 0.0f }, // 8
        { -0.5f,  0.5f, -0.5f,  1.0f, 0.0f }, // 9
        { -0.5f, -0.5f,  0.5f,  0.0f, 1.0f }, // 10
        { -0.5f, -0.5f, -0.5f,  1.0f, 1.0f }, // 11

        // Right face (X = +0.5)
        {  0.5f,  0.5f, -0.5f,  0.0f, 0.0f }, // 12
        {  0.5f,  0.5f,  0.5f,  1.0f, 0.0f }, // 13
        {  0.5f, -0.5f, -0.5f,  0.0f, 1.0f }, // 14
        {  0.5f, -0.5f,  0.5f,  1.0f, 1.0f }, // 15

        // Top face (Y = +0.5)
        { -0.5f,  0.5f,  0.5f,  0.0f, 0.0f }, // 16
        {  0.5f,  0.5f,  0.5f,  1.0f, 0.0f }, // 17
        { -0.5f,  0.5f, -0.5f,  0.0f, 1.0f }, // 18
        {  0.5f,  0.5f, -0.5f,  1.0f, 1.0f }, // 19

        // Bottom face (Y = -0.5)
        { -0.5f, -0.5f, -0.5f,  0.0f, 0.0f }, // 20
        {  0.5f, -0.5f, -0.5f,  1.0f, 0.0f }, // 21
        { -0.5f, -0.5f,  0.5f,  0.0f, 1.0f }, // 22
        {  0.5f, -0.5f,  0.5f,  1.0f, 1.0f }  // 23
    };

    const unsigned short indices[] =
    {

        // Front
        0,  1,  2,   1,  3,  2,

        // Back
        4,  5,  6,   5,  7,  6,

        // Left
        8,  9, 10,   9, 11, 10,

        // Right
        12, 13, 14,  13, 15, 14,

        // Top
        16, 17, 18,  17, 19, 18,

        // Bottom
        20, 21, 22,  21, 23, 22
    };

    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(vertices);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices;

    HRESULT hr = m_device->CreateBuffer(&bd, &initData, m_vertexBuffer.GetAddressOf());

    if (FAILED(hr))
    {
        return false;
    }

    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(indices);
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA indexData = {};
    indexData.pSysMem = indices;

    hr = m_device->CreateBuffer(&ibd, &indexData, m_indexBuffer.GetAddressOf());
    return SUCCEEDED(hr);
}

bool Graphics::InitializeConstantBuffer()
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(ConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = m_device->CreateBuffer(&bd, nullptr, m_constantBuffer.GetAddressOf());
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

bool Graphics::InitializeTexture()
{
    // Load image from file
    DirectX::ScratchImage image;

    HRESULT hr = DirectX::LoadFromWICFile(
        L"Assets/Sprites/Test.bmp",
        DirectX::WIC_FLAGS_NONE,
        nullptr,
        image
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Get image data
    const DirectX::Image* textureImage = image.GetImage(0, 0, 0);

    if (!textureImage)
    {
        return false;
    }

    // Describe GPU texture
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = static_cast<UINT>(textureImage->width);
    texDesc.Height = static_cast<UINT>(textureImage->height);
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = textureImage->format;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_IMMUTABLE;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    // Provide initial pixel data
    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = textureImage->pixels;
    initData.SysMemPitch = static_cast<UINT>(textureImage->rowPitch);

    // Create GPU texture
    hr = m_device->CreateTexture2D(
        &texDesc,
        &initData,
        m_texture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create shader resource view
    hr = m_device->CreateShaderResourceView(
        m_texture.Get(),
        nullptr,
        m_geometryTextureSRV.GetAddressOf()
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

void Graphics::PresentBuffer()
{
    m_deviceContext->OMSetRenderTargets(1, m_renderTargetView.GetAddressOf(), nullptr);

    const auto& screenBuffer = GetScreenBuffer();

    // 1. Map the dynamic GPU texture memory to upload fresh CPU pixel arrays
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    HRESULT hr = m_deviceContext->Map(m_dynamicTexture.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
    if (SUCCEEDED(hr))
    {
        uint8_t* gpuBuffer = reinterpret_cast<uint8_t*>(mappedResource.pData);
        const Color* cpuPixels = screenBuffer.GetPixels();

        // Safe memcpy accounting for texture row pitch/stride layout
        for (int y = 0; y < screenBuffer.GetHeight(); ++y)
        {
            memcpy(
                gpuBuffer + (y * mappedResource.RowPitch),
                cpuPixels + (y * screenBuffer.GetWidth()),
                screenBuffer.GetWidth() * sizeof(Color)
            );
        }
        m_deviceContext->Unmap(m_dynamicTexture.Get(), 0);
    }

    // 2. Set up Input Assembler and pipeline stages to render the quad
    UINT stride = sizeof(BufferVertex);
    UINT offset = 0;
    m_deviceContext->IASetVertexBuffers(0, 1, m_bufferVertexBuffer.GetAddressOf(), &stride, &offset);
    m_deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    m_deviceContext->IASetInputLayout(m_bufferInputLayout.Get());

    m_deviceContext->VSSetShader(m_bufferVertexShader.Get(), nullptr, 0);
    m_deviceContext->PSSetShader(m_bufferPixelShader.Get(), nullptr, 0);

    // Bind textures and filters to the Pixel Shader stage
    m_deviceContext->PSSetShaderResources(0, 1, m_textureSRV.GetAddressOf());
    m_deviceContext->PSSetSamplers(0, 1, m_samplerState.GetAddressOf());

    // 3. Draw the quad over the backbuffer
    m_deviceContext->Draw(4, 0);
}

void Graphics::DrawGeometry(float x, float y, float z)
{
    m_deviceContext->OMSetRenderTargets(1, m_renderTargetView.GetAddressOf(), m_depthStencilView.Get());
    m_deviceContext->OMSetDepthStencilState(m_depthStencilState.Get(), 0);

    ConstantBuffer cb = {};
    DirectX::XMMATRIX world =
        DirectX::XMMatrixScaling(0.5f, 0.5f, 0.5f) *
        DirectX::XMMatrixRotationX(DirectX::XM_PIDIV4) *
        DirectX::XMMatrixRotationY(DirectX::XM_PIDIV4) *
        DirectX::XMMatrixTranslation(x, y, z);

    DirectX::XMVECTOR eyePosition =
        DirectX::XMVectorSet(0.0f, 0.0f, -3.0f, 1.0f);

    DirectX::XMVECTOR focusPosition =
        DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f);

    DirectX::XMVECTOR upDirection =
        DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    DirectX::XMMATRIX view =
        DirectX::XMMatrixLookAtLH(
            eyePosition,
            focusPosition,
            upDirection
        );

    DirectX::XMMATRIX projection =
        DirectX::XMMatrixPerspectiveFovLH(
            DirectX::XMConvertToRadians(60.0f),
            800.0f / 600.0f,
            0.1f,
            100.0f
        );

    DirectX::XMMATRIX transform = world * view * projection;

    DirectX::XMStoreFloat4x4(&cb.transform, transform);

    D3D11_MAPPED_SUBRESOURCE mappedResource = {};
    HRESULT hr = m_deviceContext->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);

    if (FAILED(hr))
    {
        return;
    }

    memcpy(mappedResource.pData, &cb, sizeof(cb));

    m_deviceContext->Unmap(m_constantBuffer.Get(), 0);

    // Set up Input Assembler
    UINT stride = sizeof(Vertex);
    UINT offset = 0;

    m_deviceContext->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    m_deviceContext->IASetIndexBuffer(m_indexBuffer.Get(), DXGI_FORMAT_R16_UINT, 0);
    m_deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_deviceContext->IASetInputLayout(m_inputLayout.Get());

    // Bind shaders
    m_deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    m_deviceContext->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    m_deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);

    m_deviceContext->PSSetShaderResources(0, 1, m_geometryTextureSRV.GetAddressOf());
    m_deviceContext->PSSetSamplers(0, 1, m_geometrySamplerState.GetAddressOf());

    // Draw the triangle
    m_deviceContext->DrawIndexed(36, 0, 0);
}

void Graphics::BeginFrame(float r, float g, float b)
{
    float color[4] = { r, g, b, 1.0f };
    m_deviceContext->ClearRenderTargetView(m_renderTargetView.Get(), color);
    // Clear depth stencil buffer
    m_deviceContext->ClearDepthStencilView(m_depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    m_deviceContext->OMSetRenderTargets(1, m_renderTargetView.GetAddressOf(), nullptr);
}

void Graphics::EndFrame()
{
    m_swapChain->Present(1, 0); // V-Sync enabled
}

ScreenBuffer& Graphics::GetScreenBuffer()
{
    return *m_screenBuffer;
}

const ScreenBuffer& Graphics::GetScreenBuffer() const
{
    return *m_screenBuffer;
}
