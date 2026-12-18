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

    DirectX::XMVECTOR forward = GetForwardDirection();

    DirectX::XMVECTOR upDirection = DirectX::XMVectorSet(
        m_upDirection.x,
        m_upDirection.y,
        m_upDirection.z,
        0.0f
    );

    return DirectX::XMMatrixLookToLH(
        position,
        forward,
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

DirectX::XMFLOAT3 Camera::GetPosition() const
{
    return m_position;
}

void Camera::Move(float dx, float dy, float dz)
{
    m_position.x += dx;
    m_position.y += dy;
    m_position.z += dz;
}

void Camera::MoveLocal(float dx, float dy, float dz)
{
    DirectX::XMVECTOR movement =
        DirectX::XMVectorSet(dx, dy, dz, 0.0f);

    movement = DirectX::XMVector3TransformNormal(
        movement,
        GetRotationMatrix()
    );

    DirectX::XMFLOAT3 offset = {};
    DirectX::XMStoreFloat3(&offset, movement);

    Move(offset.x, offset.y, offset.z);
}

void Camera::Rotate(float deltaPitch, float deltaYaw)
{
    m_pitch += deltaPitch;
    m_yaw += deltaYaw;

    constexpr float maxPitch = DirectX::XMConvertToRadians(89.0f);

    if (m_pitch > maxPitch)
    {
        m_pitch = maxPitch;
    }
    else if (m_pitch < -maxPitch)
    {
        m_pitch = -maxPitch;
    }
}

DirectX::XMVECTOR Camera::GetForwardDirection() const
{
    DirectX::XMVECTOR forward =
        DirectX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);

    return DirectX::XMVector3TransformNormal(
        forward,
        GetRotationMatrix()
    );
}

DirectX::XMMATRIX Camera::GetRotationMatrix() const
{
    return DirectX::XMMatrixRotationRollPitchYaw(
        m_pitch,
        m_yaw,
        0.0f
    );
}

