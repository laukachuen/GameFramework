#include "Texture.h"
#include <DirectXTex.h>

bool Texture::Load(ID3D11Device& device, const std::wstring& filepath)
{
    // Load image from file
    DirectX::ScratchImage scratchImage;

    HRESULT hr = DirectX::LoadFromWICFile(
        filepath.c_str(),
        DirectX::WIC_FLAGS_NONE,
        nullptr,
        scratchImage
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Get image data
    const DirectX::Image* image = scratchImage.GetImage(0, 0, 0);

    if (!image)
    {
        return false;
    }

    // Describe GPU texture
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = static_cast<UINT>(image->width);
    texDesc.Height = static_cast<UINT>(image->height);
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = image->format;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_IMMUTABLE;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    // Provide initial pixel data
    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = image->pixels;
    initData.SysMemPitch = static_cast<UINT>(image->rowPitch);

    // Create GPU texture
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;

    hr = device.CreateTexture2D(
        &texDesc,
        &initData,
        texture.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create shader resource view
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> textureSRV;

    hr = device.CreateShaderResourceView(
        texture.Get(),
        nullptr,
        textureSRV.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Store successfully created resources
    m_texture = texture;
    m_textureSRV = textureSRV;

    return true;
}

void Texture::Bind(ID3D11DeviceContext& deviceContext, UINT slot) const
{
    deviceContext.PSSetShaderResources(
        slot,
        1,
        m_textureSRV.GetAddressOf()
    );
}