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

void SoftwareRenderer::DrawString(const Font& font, const std::string& text, int destX, int destY, Color color)
{
    int cursorX = destX;
    int baselineY = destY + font.GetAscender();

    for (char c : text)
    {
        const Font::Glyph* glyph = font.GetGlyph(c);

        if (!glyph)
        {
            continue;
        }

        int glyphX = cursorX + glyph->left;
        int glyphY = baselineY - glyph->top;

        for (int y = 0; y < glyph->height; ++y)
        {
            for (int x = 0; x < glyph->width; ++x)
            {
                uint8_t coverage = glyph->pixels[y * glyph->width + x];

                if (coverage > 0)
                {
                    m_frameBuffer.SetPixel(glyphX + x, glyphY + y, color);
                }
            }
        }

        cursorX += glyph->advance;
    }
}
