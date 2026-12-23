#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>

class Camera;
struct DirectionalLight;
class Mesh;
class Texture;
class Shader;
class Transform;

class Renderer3D
{
public:
    Renderer3D() = default;
    ~Renderer3D() = default;

    Renderer3D(const Renderer3D&) = delete;
    Renderer3D& operator=(const Renderer3D&) = delete;

    bool Initialize(ID3D11Device& device);

    void SetCamera(ID3D11DeviceContext& context, const Camera& camera);
    void SetDirectionalLight(ID3D11DeviceContext& context, const DirectionalLight& light);

    void DrawGeometry(ID3D11DeviceContext& context, const Mesh& mesh, const Texture& texture, const Shader& shader, const Transform& transform);

private:
    bool InitializeObjectConstantBuffer(ID3D11Device& device);
    bool InitializeCameraConstantBuffer(ID3D11Device& device);
    bool InitializeLightConstantBuffer(ID3D11Device& device);
    bool InitializeSamplerState(ID3D11Device& device);

private:
    struct ObjectConstantBuffer
    {
        DirectX::XMFLOAT4X4 world;
        DirectX::XMFLOAT4X4 normalMatrix;
    };

    struct CameraConstantBuffer
    {
        DirectX::XMFLOAT4X4 viewProjection;
        DirectX::XMFLOAT4 cameraPosition;
    };

    struct LightConstantBuffer
    {
        DirectX::XMFLOAT3 directionToLight;
        float intensity;

        DirectX::XMFLOAT3 color;
        float padding;
    };

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer>       m_objectConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer>       m_cameraConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer>       m_lightConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_geometrySamplerState;
};