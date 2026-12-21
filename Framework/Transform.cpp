#include "Transform.h"

void Transform::SetPosition(float x, float y, float z)
{
    m_position = { x, y, z };
}

void Transform::SetRotation(float x, float y, float z)
{
    m_rotation = { x, y, z };
}

void Transform::SetScale(float x, float y, float z)
{
    m_scale = { x, y, z };
}

DirectX::XMMATRIX Transform::GetWorldMatrix() const
{
    const DirectX::XMMATRIX scale = DirectX::XMMatrixScaling(
        m_scale.x,
        m_scale.y,
        m_scale.z
    );

    const DirectX::XMMATRIX rotation =
        DirectX::XMMatrixRotationX(m_rotation.x) *
        DirectX::XMMatrixRotationY(m_rotation.y) *
        DirectX::XMMatrixRotationZ(m_rotation.z);

    const DirectX::XMMATRIX translation = DirectX::XMMatrixTranslation(
        m_position.x,
        m_position.y,
        m_position.z
    );

    return scale * rotation * translation;
}