#include "Shader.h"
#include <d3dcompiler.h>

#pragma comment(lib, "d3dcompiler.lib")

bool Shader::Initialize(ID3D11Device& device, const std::wstring& shaderPath, const std::vector<D3D11_INPUT_ELEMENT_DESC>& layout)
{
    if (shaderPath.empty() || layout.empty())
    {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> inputLayout;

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
        vertexShader.GetAddressOf()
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
        pixelShader.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create Input Layout
    hr = device.CreateInputLayout(
        layout.data(),
        static_cast<UINT>(layout.size()),
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        inputLayout.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Store resources after successful initialization
    m_vertexShader = vertexShader;
    m_pixelShader = pixelShader;
    m_inputLayout = inputLayout;

    return true;
}

void Shader::Bind(ID3D11DeviceContext& context) const
{
    context.IASetInputLayout(m_inputLayout.Get());
    context.VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context.PSSetShader(m_pixelShader.Get(), nullptr, 0);
}