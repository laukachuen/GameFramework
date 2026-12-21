#pragma once
#include <DirectXMath.h>

class Transform
{
public:
    Transform() = default;

    void SetPosition(float x, float y, float z);
    void SetRotation(float x, float y, float z);
    void SetScale(float x, float y, float z);

    DirectX::XMMATRIX GetWorldMatrix() const;

private:
    DirectX::XMFLOAT3 m_position = { 0.0f, 0.0f, 0.0f };
    DirectX::XMFLOAT3 m_rotation = { 0.0f, 0.0f, 0.0f };
    DirectX::XMFLOAT3 m_scale = { 1.0f, 1.0f, 1.0f };
};