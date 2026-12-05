#pragma once
#include <string>
#include <vector>
#include "Color.h"

class Image
{
public:
    Image() = default;

    bool Load(const std::wstring& filepath);

    Color GetPixel(int x, int y) const;
    int GetWidth() const;
    int GetHeight() const;

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<Color> m_pixels;
};