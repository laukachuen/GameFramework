#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <string>

class FrameBuffer;

class FrameBufferPresenter
{
public:
    FrameBufferPresenter() = default;
    ~FrameBufferPresenter() = default;

    FrameBufferPresenter(const FrameBufferPresenter&) = delete;
    FrameBufferPresenter& operator=(const FrameBufferPresenter&) = delete;

    bool Initialize(ID3D11Device& device, int width, int height, const std::wstring& shaderDirectory);

    void Present(ID3D11DeviceContext& context, const FrameBuffer& frameBuffer);

private:
    bool InitializeTexture(ID3D11Device& device, int width, int height);
    bool InitializeSamplerState(ID3D11Device& device);
    bool InitializeShaders(ID3D11Device& device, const std::wstring& shaderDirectory);
    bool InitializeQuad(ID3D11Device& device);

private:
    struct BufferVertex
    {
        float x, y, z, w;
        float u, v;
    };

private:
    Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_dynamicTexture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_textureSRV;
    Microsoft::WRL::ComPtr<ID3D11SamplerState>       m_samplerState;

    Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout>        m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer>             m_vertexBuffer;
};