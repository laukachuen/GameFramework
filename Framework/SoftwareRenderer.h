#pragma once
#include "FrameBuffer.h"
#include "Image.h"
#include "Font.h"
#include <string>

class SoftwareRenderer
{
public: 
	explicit SoftwareRenderer(FrameBuffer& frameBuffer);

	void DrawImage(const Image& image, int destX, int destY);
	void DrawString(const Font& font, const std::string& text, int destX, int destY, Color color = Color::White());

private:
	FrameBuffer& m_frameBuffer;
};