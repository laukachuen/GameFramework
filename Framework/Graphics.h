#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <string>

#pragma comment(lib, "d3d11.lib")

class Texture;

class Graphics
{
public:
    Graphics(HWND hWnd, int width, int height, const std::wstring& shaderDirectory); // Pass the shader file path during initialization
    ~Graphics() = default; // ComPtr automatically handles resource cleanup (RAII)

    // Disallow copying to prevent resource duplication issues
    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;

    void BeginFrame(float r, float g, float b);
    void EndFrame();

    void DrawGeometry(const Texture& texture, float x, float y, float z);

    ID3D11Device& GetDevice() const;
    ID3D11DeviceContext& GetDeviceContext() const;

private:
    // GPU Hardware Rendering
    bool InitializeHardwareShaders();
    bool InitializeGeometry();
    bool InitializeConstantBuffer();

    bool InitializeDepthStencil(int width, int height);
    bool InitializeSamplerState();

private:
    std::wstring m_shaderDirectory;

    struct Vertex
    {
        float x, y, z;
        float u, v;
    };

    struct ConstantBuffer
    {
        DirectX::XMFLOAT4X4 transform;
    };

private:
    // Core DirectX 11 Interfaces wrapped in ComPtr
    Microsoft::WRL::ComPtr<ID3D11Device>            m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>     m_deviceContext;
    Microsoft::WRL::ComPtr<IDXGISwapChain>          m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>  m_renderTargetView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D>         m_depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView>  m_depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthStencilState;

    // GPU Hardware Rendering
    Microsoft::WRL::ComPtr<ID3D11VertexShader>     m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader>      m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout>      m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer>           m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer>           m_constantBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer>           m_indexBuffer;
    Microsoft::WRL::ComPtr<ID3D11SamplerState>     m_geometrySamplerState;
};