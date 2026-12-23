#include "Renderer3D.h"
#include "Camera.h"
#include "DirectionalLight.h"
#include "Mesh.h"
#include "Texture.h"
#include "Shader.h"
#include "Transform.h"

#include <cstring>
#include <stdexcept>

bool Renderer3D::Initialize(ID3D11Device& device)
{
    if (!InitializeObjectConstantBuffer(device))
    {
        return false;
    }

    if (!InitializeCameraConstantBuffer(device))
    {
        return false;
    }

    if (!InitializeLightConstantBuffer(device))
    {
        return false;
    }

    if (!InitializeSamplerState(device))
    {
        return false;
    }

    return true;
}

void Renderer3D::SetCamera(ID3D11DeviceContext& context, const Camera& camera)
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

    HRESULT hr = context.Map(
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

    context.Unmap(m_cameraConstantBuffer.Get(), 0);

    // Bind camera constant buffer
    context.VSSetConstantBuffers(
        2, 1, m_cameraConstantBuffer.GetAddressOf()
    );

    context.PSSetConstantBuffers(
        2, 1, m_cameraConstantBuffer.GetAddressOf()
    );
}

void Renderer3D::SetDirectionalLight(ID3D11DeviceContext& context, const DirectionalLight& light)
{
    LightConstantBuffer data = {};
    data.directionToLight = light.directionToLight;
    data.intensity = light.intensity;
    data.color = light.color;

    // Upload light data
    D3D11_MAPPED_SUBRESOURCE mapped = {};

    HRESULT hr = context.Map(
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

    std::memcpy(mapped.pData, &data, sizeof(data));

    context.Unmap(m_lightConstantBuffer.Get(), 0);

    // Bind light constant buffer
    context.PSSetConstantBuffers(
        1, 1, m_lightConstantBuffer.GetAddressOf()
    );
}

void Renderer3D::DrawGeometry(ID3D11DeviceContext& context, const Mesh& mesh, const Texture& texture, const Shader& shader, const Transform& transform)
{
    ObjectConstantBuffer cb = {};

    DirectX::XMMATRIX world = transform.GetWorldMatrix();

    DirectX::XMMATRIX normalMatrix =
        DirectX::XMMatrixTranspose(
            DirectX::XMMatrixInverse(nullptr, world)
        );

    DirectX::XMStoreFloat4x4(&cb.world, world);
    DirectX::XMStoreFloat4x4(&cb.normalMatrix, normalMatrix);

    // Update object constant buffer
    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    HRESULT hr = context.Map(
        m_objectConstantBuffer.Get(),
        0,
        D3D11_MAP_WRITE_DISCARD,
        0,
        &mappedResource
    );

    if (FAILED(hr))
    {
        throw std::runtime_error("Failed to map object constant buffer.");
    }

    std::memcpy(mappedResource.pData, &cb, sizeof(cb));

    context.Unmap(m_objectConstantBuffer.Get(), 0);

    // Bind geometry
    mesh.Bind(context);

    context.IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST
    );

    // Bind rendering resources
    shader.Bind(context);

    context.VSSetConstantBuffers(
        0, 1, m_objectConstantBuffer.GetAddressOf()
    );

    texture.Bind(context);

    context.PSSetSamplers(
        0, 1, m_geometrySamplerState.GetAddressOf()
    );

    // Draw geometry
    context.DrawIndexed(mesh.GetIndexCount(), 0, 0);
}

bool Renderer3D::InitializeObjectConstantBuffer(ID3D11Device& device)
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(ObjectConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = device.CreateBuffer(
        &bd,
        nullptr,
        m_objectConstantBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Renderer3D::InitializeCameraConstantBuffer(ID3D11Device& device)
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(CameraConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = device.CreateBuffer(
        &bd,
        nullptr,
        m_cameraConstantBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Renderer3D::InitializeLightConstantBuffer(ID3D11Device& device)
{
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(LightConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = device.CreateBuffer(
        &bd,
        nullptr,
        m_lightConstantBuffer.GetAddressOf()
    );

    return SUCCEEDED(hr);
}

bool Renderer3D::InitializeSamplerState(ID3D11Device& device)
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
        m_geometrySamplerState.GetAddressOf()
    );

    return SUCCEEDED(hr);
}