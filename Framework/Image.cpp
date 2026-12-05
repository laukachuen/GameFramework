#include "Image.h"
#include <DirectXTex.h>

bool Image::Load(const std::wstring& filepath)
{
    DirectX::ScratchImage scratchImage;

    HRESULT hr = DirectX::LoadFromWICFile(
        filepath.c_str(),
        DirectX::WIC_FLAGS_IGNORE_SRGB,
        nullptr,
        scratchImage
    );

    if (FAILED(hr))
    {
        return false;
    }

    const DirectX::Image* image = scratchImage.GetImage(0, 0, 0);

    if (!image)
    {
        return false;
    }

    // Standardize pixel format
    DirectX::ScratchImage convertedImage;

    if (image->format != DXGI_FORMAT_R8G8B8A8_UNORM)
    {
        hr = DirectX::Convert(
            *image,
            DXGI_FORMAT_R8G8B8A8_UNORM,
            DirectX::TEX_FILTER_DEFAULT,
            DirectX::TEX_THRESHOLD_DEFAULT,
            convertedImage
        );

        if (FAILED(hr))
        {
            return false;
        }

        image = convertedImage.GetImage(0, 0, 0);

        if (!image)
        {
            return false;
        }
    }

    // Store image dimensions
    m_width = static_cast<int>(image->width);
    m_height = static_cast<int>(image->height);

    m_pixels.resize(image->width * image->height);

    // Copy pixel data
    for (int y = 0; y < m_height; ++y)
    {
        const uint8_t* row = image->pixels + y * image->rowPitch;

        for (int x = 0; x < m_width; ++x)
        {
            const uint8_t* pixel = row + x * 4;

            const uint8_t r = pixel[0];
            const uint8_t g = pixel[1];
            const uint8_t b = pixel[2];
            const uint8_t a = pixel[3];

            m_pixels[y * m_width + x] = Color(r, g, b, a);
        }
    }

    return true;
}

Color Image::GetPixel(int x, int y) const
{ 
    return m_pixels[y * m_width + x]; 
}

int Image::GetWidth() const 
{ 
    return m_width; 
}

int Image::GetHeight() const 
{ 
    return m_height; 
}
