#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <string>
#include <vector>

class Shader
{
public:
    Shader() = default;
    ~Shader() = default;

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    bool Initialize(ID3D11Device& device, const std::wstring& shaderPath, const std::vector<D3D11_INPUT_ELEMENT_DESC>& layout);

    void Bind(ID3D11DeviceContext& context) const;

private:
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
};