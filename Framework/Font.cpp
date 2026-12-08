#include "Font.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstring>

bool Font::Load(const std::string& filepath, int pixelSize)
{
    if (pixelSize <= 0)
    {
        return false;
    }

    // Manage temporary FreeType resources
    struct FreeTypeResources
    {
        FT_Library library = nullptr;
        FT_Face face = nullptr;

        ~FreeTypeResources()
        {
            if (face)
            {
                FT_Done_Face(face);
            }

            if (library)
            {
                FT_Done_FreeType(library);
            }
        }
    };

    FreeTypeResources resources;

    // Initialize FreeType
    if (FT_Init_FreeType(&resources.library))
    {
        return false;
    }

    // Load font face
    if (FT_New_Face(resources.library, filepath.c_str(), 0, &resources.face))
    {
        return false;
    }

    // Set font size
    if (FT_Set_Pixel_Sizes(resources.face, 0, pixelSize))
    {
        return false;
    }

    // Temporary glyph storage
    std::unordered_map<char, Glyph> glyphs;

    // Load printable ASCII characters
    for (int c = 32; c <= 126; ++c)
    {
        // Skip unavailable characters
        if (FT_Get_Char_Index(resources.face, c) == 0)
        {
            continue;
        }

        if (FT_Load_Char(resources.face, c, FT_LOAD_RENDER))
        {
            return false;
        }

        FT_GlyphSlot slot = resources.face->glyph;
        const auto& bitmap = slot->bitmap;

        Glyph glyph;

        glyph.width = static_cast<int>(bitmap.width);
        glyph.height = static_cast<int>(bitmap.rows);

        glyph.left = slot->bitmap_left;
        glyph.top = slot->bitmap_top;
        glyph.advance = static_cast<int>(slot->advance.x >> 6);

        // Copy glyph bitmap
        if (glyph.width > 0 && glyph.height > 0)
        {
            if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY ||
                bitmap.num_grays != 256 ||
                bitmap.pitch < glyph.width ||
                !bitmap.buffer)
            {
                return false;
            }

            glyph.pixels.resize(static_cast<size_t>(glyph.width)* glyph.height);

            for (int y = 0; y < glyph.height; ++y)
            {
                std::memcpy(
                    glyph.pixels.data() + y * glyph.width,
                    bitmap.buffer + y * bitmap.pitch,
                    glyph.width
                );
            }
        }

        glyphs.emplace(static_cast<char>(c), std::move(glyph));
    }

    if (glyphs.empty())
    {
        return false;
    }

    // Store font metrics
    m_ascender = static_cast<int>(resources.face->size->metrics.ascender >> 6);
    m_lineHeight = static_cast<int>(resources.face->size->metrics.height >> 6);

    // Store loaded glyphs
    m_glyphs = std::move(glyphs);

    return true;
}

const Font::Glyph* Font::GetGlyph(char character) const
{
    auto it = m_glyphs.find(character);

    if (it == m_glyphs.end())
    {
        return nullptr;
    }

    return &it->second;
}

int Font::GetAscender() const
{
    return m_ascender;
}

int Font::GetLineHeight() const
{
    return m_lineHeight;
}

std::pair<int, int> Font::CalculateStringSize(const std::string& text) const
{
    int width = 0;

    for (char c : text)
    {
        const Glyph* glyph = GetGlyph(c);

        if (glyph)
        {
            width += glyph->advance;
        }
    }

    return { width, m_lineHeight };
}
