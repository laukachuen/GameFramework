#pragma once
#include "FrameBuffer.h"
#include "Image.h"

class SoftwareRenderer
{
public: 
	explicit SoftwareRenderer(FrameBuffer& frameBuffer);

	void DrawImage(const Image& image, int destX, int destY);

private:
	FrameBuffer& m_frameBuffer;
};