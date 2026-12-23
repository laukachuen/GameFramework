#pragma once
#include <d3d11.h>
#include <wrl/client.h>

#pragma comment(lib, "d3d11.lib")

class Graphics
{
public:
    Graphics(HWND hWnd, int width, int height);
    ~Graphics() = default;

    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;

    void BeginFrame(float r, float g, float b);
    void EndFrame();

    ID3D11Device& GetDevice() const;
    ID3D11DeviceContext& GetDeviceContext() const;

    void BindBackBuffer(bool enableDepth);

private:
    bool InitializeDeviceAndSwapChain(HWND hWnd, int width, int height);

    bool InitializeRenderTarget();

    bool InitializeDepthStencil(int width, int height);

    void InitializeViewport(int width, int height);

private:
    Microsoft::WRL::ComPtr<ID3D11Device>            m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>     m_deviceContext;
    Microsoft::WRL::ComPtr<IDXGISwapChain>          m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>  m_renderTargetView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D>         m_depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView>  m_depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthStencilState;
};