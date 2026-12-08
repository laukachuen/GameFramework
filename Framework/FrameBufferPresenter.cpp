#include "FrameBufferPresenter.h"
#include "FrameBuffer.h"
#include "Color.h"
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

bool FrameBufferPresenter::Initialize(ID3D11Device& device, int width, int height, const std::wstring& shaderDirectory)
{
    if (width <= 0 || height <= 0)
    {
        return false;
    }

    if (!InitializeTexture(device, width, height))
    {
        return false;
    }

    if (!InitializeSamplerState(device))
    {
        return false;
    }

    if (!InitializeShaders(device, shaderDirectory))
    {
        return false;
    }

    if (!InitializeQuad(device))
    {
        return false;
    }

    return true;
}

void FrameBufferPresenter::Present(ID3D11DeviceContext& context, const FrameBuffer& frameBuffer)
{
    // 1. Validate dimensions
    D3D11_TEXTURE2D_DESC desc{};
    m_dynamicTexture->GetDesc(&desc);

    if (frameBuffer.GetWidth() != static_cast<int>(desc.Width) ||
        frameBuffer.GetHeight() != static_cast<int>(desc.Height))
    {
        throw std::invalid_argument("FrameBuffer size mismatch.");
    }

    // 2. Upload CPU pixels to GPU texture
    D3D11_MAPPED_SUBRESOURCE mappedResource{};

    HRESULT hr = context.Map(
        m_dynamicTexture.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource
    );

    if (FAILED(hr))
    {
        return;
    }

    auto* gpuBuffer = static_cast<std::uint8_t*>(mappedResource.pData);

    const Color* cpuPixels = frameBuffer.GetPixels();

    for (int y = 0; y < frameBuffer.GetHeight(); ++y)
    {
        std::memcpy(
            gpuBuffer + (y * mappedResource.RowPitch),
            cpuPixels + (y * frameBuffer.GetWidth()),
            frameBuffer.GetWidth() * sizeof(Color)
        );
    }

    context.Unmap(m_dynamicTexture.Get(), 0);

    // 3. Set up Input Assembler
    UINT stride = sizeof(BufferVertex);
    UINT offset = 0;

    context.IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    context.IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    context.IASetInputLayout(m_inputLayout.Get());

    // 4. Bind shaders
    context.VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context.PSSetShader(m_pixelShader.Get(), nullptr, 0);

    // 5. Bind texture and sampler
    context.PSSetShaderResources(0, 1, m_textureSRV.GetAddressOf());
    context.PSSetSamplers(0, 1, m_samplerState.GetAddressOf());

    // 6. Draw fullscreen quad
    context.Draw(4, 0);
}

bool FrameBufferPresenter::InitializeTexture(ID3D11Device& device, int width, int height)
{
    D3D11_TEXTURE2D_DESC texDesc = {};

    texDesc.Width = static_cast<UINT>(width);
    texDesc.Height = static_cast<UINT>(height);
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.SampleDesc.Quality = 0;
    texDesc.Usage = D3D11_USAGE_DYNAMIC;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    texDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    texDesc.MiscFlags = 0;

    HRESULT hr = device.CreateTexture2D(
        &texDesc,
        nullptr,
        m_dynamicTexture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    hr = device.CreateShaderResourceView(
        m_dynamicTexture.Get(),
        nullptr,
        m_textureSRV.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool FrameBufferPresenter::InitializeSamplerState(ID3D11Device& device)
{
    D3D11_SAMPLER_DESC sampDesc = {};

    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampDesc.MinLOD = 0.0f;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

    HRESULT hr = device.CreateSamplerState(
        &sampDesc,
        m_samplerState.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool FrameBufferPresenter::InitializeShaders(ID3D11Device& device, const std::wstring& shaderDirectory)
{
    const std::wstring shaderPath = shaderDirectory + L"BufferShaders.hlsl";

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    // Compile Vertex Shader
    HRESULT hr = D3DCompileFromFile(
        shaderPath.c_str(),
        nullptr,
        nullptr,
        "VS_Main",
        "vs_5_0",
        0,
        0,
        vsBlob.GetAddressOf(),
        errorBlob.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Compile Pixel Shader
    hr = D3DCompileFromFile(
        shaderPath.c_str(),
        nullptr,
        nullptr,
        "PS_Main",
        "ps_5_0",
        0,
        0,
        psBlob.GetAddressOf(),
        errorBlob.ReleaseAndGetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create Vertex Shader
    hr = device.CreateVertexShader(
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        m_vertexShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create Pixel Shader
    hr = device.CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_pixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create Input Layout
    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    hr = device.CreateInputLayout(
        layout,
        2,
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        m_inputLayout.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool FrameBufferPresenter::InitializeQuad(ID3D11Device& device)
{
    const BufferVertex vertices[] =
    {
        { -1.0f,  1.0f, 0.0f, 1.0f, 0.0f, 0.0f },
        {  1.0f,  1.0f, 0.0f, 1.0f, 1.0f, 0.0f },
        { -1.0f, -1.0f, 0.0f, 1.0f, 0.0f, 1.0f },
        {  1.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f }
    };

    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(vertices);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices;

    HRESULT hr = device.CreateBuffer(
        &bd,
        &initData,
        m_vertexBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}
