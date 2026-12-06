#include "FrameBuffer.h"
#include <algorithm>

FrameBuffer::FrameBuffer(int width, int height)
    : m_width(width), m_height(height)
{
    // Pre-allocate memory for the pixel array and default to solid black (0xFF000000)
    size_t totalPixels = static_cast<size_t>(m_width * m_height);
    m_pixels.resize(totalPixels, Color::Black());
}

void FrameBuffer::Clear(Color color)
{
    // Efficiently fill the entire contiguous memory block with the target color
    std::fill(m_pixels.begin(), m_pixels.end(), color);
}

void FrameBuffer::SetPixel(int x, int y, Color color)
{
    // Boundary check to prevent out-of-bounds memory writes which causes crashes
    if (x < 0 || x >= m_width || y < 0 || y >= m_height)
    {
        return;
    }

    // Convert 2D screen coordinates to 1D flat array index
    int index = y * m_width + x;
    m_pixels[index] = color; 
}

const Color* FrameBuffer::GetPixels() const
{ 
    return m_pixels.data(); 
}

int FrameBuffer::GetWidth() const 
{ 
    return m_width; 
}

int FrameBuffer::GetHeight() const 
{ 
    return m_height; 
}

void FrameBuffer::DrawImage(const Image& image, int destX, int destY)
{
    for (int y = 0; y < image.GetHeight(); ++y)
    {
        for (int x = 0; x < image.GetWidth(); ++x)
        {
            Color color = image.GetPixel(x, y);

            SetPixel(destX + x, destY + y, color);
        }
    }
}
