#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <string>


class Texture
{
public:
	Texture() = default;

	bool Load(ID3D11Device& device, const std::wstring& filepath);
	void Bind(ID3D11DeviceContext& deviceContext, UINT slot = 0) const;

private:
	Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texture;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_textureSRV;

};