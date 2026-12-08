#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <utility>

class Font
{
public:
	struct Glyph
	{
		int width = 0;
		int height = 0;

		int left = 0;
		int top = 0;
		int advance = 0;

		std::vector<uint8_t> pixels;
	};

public:
	Font() = default;
	~Font() = default;

	bool Load(const std::string& filepath, int pixelSize);

	const Glyph* GetGlyph(char character) const;

	int GetAscender() const;
	int GetLineHeight() const;

	std::pair<int, int> CalculateStringSize(const std::string& text) const;

private:
	int m_ascender = 0;
	int m_lineHeight = 0;

	std::unordered_map<char, Glyph> m_glyphs;
};