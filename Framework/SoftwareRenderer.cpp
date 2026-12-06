#include "SoftwareRenderer.h"

SoftwareRenderer::SoftwareRenderer(FrameBuffer& frameBuffer)
	: m_frameBuffer(frameBuffer)
{}

void SoftwareRenderer::DrawImage(const Image& image, int destX, int destY)
{
    for (int y = 0; y < image.GetHeight(); ++y)
    {
        for (int x = 0; x < image.GetWidth(); ++x)
        {
            Color color = image.GetPixel(x, y);

            m_frameBuffer.SetPixel(destX + x, destY + y, color);
        }
    }
}