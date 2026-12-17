#include "Camera.h"

Camera::Camera(float aspectRatio)
    : m_aspectRatio(aspectRatio)
{
}

DirectX::XMMATRIX Camera::GetViewMatrix() const
{
    DirectX::XMVECTOR position = DirectX::XMVectorSet(
        m_position.x,
        m_position.y,
        m_position.z,
        1.0f
    );

    DirectX::XMVECTOR target = DirectX::XMVectorSet(
        m_target.x,
        m_target.y,
        m_target.z,
        1.0f
    );

    DirectX::XMVECTOR upDirection = DirectX::XMVectorSet(
        m_upDirection.x,
        m_upDirection.y,
        m_upDirection.z,
        0.0f
    );

    return DirectX::XMMatrixLookAtLH(
        position,
        target,
        upDirection
    );
}

DirectX::XMMATRIX Camera::GetProjectionMatrix() const
{
    return DirectX::XMMatrixPerspectiveFovLH(
        DirectX::XMConvertToRadians(m_fovDegrees),
        m_aspectRatio,
        m_nearZ,
        m_farZ
    );
}