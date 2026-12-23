#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>

#include "DirectionalLight.h"

#pragma comment(lib, "d3d11.lib")

class Texture;
class Mesh;
class Shader;
class Camera;
class Transform;

class Graphics
{
public:
    Graphics(HWND hWnd, int width, int height);
    ~Graphics() = default;

    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;

    void BeginFrame(float r, float g, float b);
    void EndFrame();

    void DrawGeometry(const Mesh& mesh, const Texture& texture, const Shader& shader, const Transform& transform);

    ID3D11Device& GetDevice() const;
    ID3D11DeviceContext& GetDeviceContext() const;

    void BindBackBuffer(bool enableDepth);

    void SetDirectionalLight(const DirectionalLight& light);
    void SetCamera(const Camera& camera);

private:
    // Core DirectX 11 Initialization
    bool InitializeDeviceAndSwapChain(HWND hWnd, int width, int height);

    bool InitializeRenderTarget();

    bool InitializeDepthStencil(int width, int height);

    void InitializeViewport(int width, int height);

    // GPU Hardware Rendering
    bool InitializeObjectConstantBuffer();
    bool InitializeLightConstantBuffer(); 
    bool InitializeCameraConstantBuffer();

    bool InitializeSamplerState();

private:
    struct ObjectConstantBuffer
    {
        DirectX::XMFLOAT4X4 world;
        DirectX::XMFLOAT4X4 normalMatrix;
    };

    struct LightConstantBuffer
    {
        DirectX::XMFLOAT3 directionToLight;
        float intensity;

        DirectX::XMFLOAT3 color;
        float padding;
    };

    struct CameraConstantBuffer
    {
        DirectX::XMFLOAT4X4 viewProjection;
        DirectX::XMFLOAT4 cameraPosition;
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
    Microsoft::WRL::ComPtr<ID3D11Buffer>           m_objectConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer>           m_lightConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer>           m_cameraConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11SamplerState>     m_geometrySamplerState;
};