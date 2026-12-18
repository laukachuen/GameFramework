#pragma once

#include <DirectXMath.h>

class Camera
{
public:
	explicit Camera(float aspectRatio);

	DirectX::XMMATRIX GetViewMatrix() const;
	DirectX::XMMATRIX GetProjectionMatrix() const;

	DirectX::XMFLOAT3 GetPosition() const;

	void Move(float dx, float dy, float dz);
	void MoveLocal(float dx, float dy, float dz);
	void Rotate(float deltaPitch, float deltaYaw);

private:
	DirectX::XMVECTOR GetForwardDirection() const;
	DirectX::XMMATRIX GetRotationMatrix() const;

private:
	DirectX::XMFLOAT3 m_position    = { 0.0f, 0.0f, -3.0f };
	DirectX::XMFLOAT3 m_upDirection = { 0.0f, 1.0f,  0.0f };

	float m_pitch = 0.0f;
	float m_yaw = 0.0f;

	float m_fovDegrees = 60.0f;
	float m_aspectRatio;
	float m_nearZ = 0.1f;
	float m_farZ = 100.0f;


};