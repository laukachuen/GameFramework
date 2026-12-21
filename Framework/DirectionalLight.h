#pragma once
#include <DirectXMath.h>

struct DirectionalLight
{
	DirectX::XMFLOAT3 directionToLight = { 0.0f, 1.0f, 0.0f };
	DirectX::XMFLOAT3 color = { 1.0f, 1.0f, 1.0f };
	float intensity = 1.0f;
};