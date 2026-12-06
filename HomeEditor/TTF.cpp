// Taken from https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/samples/SDL2/SDL2/TTF.cpp

#include "TTF.h"

#include <stdio.h>

FT_Library ftLib;

bool InitFont(FT_Face* face, const char* fontPath, int fontSize)
{
    int rc;

    rc = FT_New_Face(ftLib, fontPath, 0, face);

    if (rc < 0)
        return false;

    rc = FT_Set_Pixel_Sizes(*face, 0, fontSize);

    if (rc < 0)
        return false;

    return true;
}

int SetText(SDL_Surface* surface, const char* txt, FT_Face face, SDL_Color fgColor)
{
    int rc;
    int xOffset = 0;
    int yOffset = 0;
    int totalWidth = 0;
    uint32_t* pixels = (uint32_t*)surface->pixels;

    // Get the glyph slot for bitmap and font metrics
    FT_GlyphSlot slot = face->glyph;

    // Iterate each character of the text to write to the screen
    for (int n = 0; n < strlen(txt); n++)
    {
        FT_UInt glyph_index;

        // Get the glyph for the ASCII code
        glyph_index = FT_Get_Char_Index(face, txt[n]);

        // Load and render in 8-bit color
        rc = FT_Load_Glyph(face, glyph_index, FT_LOAD_DEFAULT);

        if (rc)
            continue;

        rc = FT_Render_Glyph(slot, ft_render_mode_normal);

        if (rc)
            continue;

        // Parse and write the bitmap to the frame buffer
        for (int yPos = 0; yPos < slot->bitmap.rows; yPos++)
        {
            for (int xPos = 0; xPos < slot->bitmap.width; xPos++)
            {
                // Decode the 8-bit bitmap
                char pixel = slot->bitmap.buffer[(yPos * slot->bitmap.width) + xPos];

                // Get new pixel coordinates to account for the character position and baseline, as well as newlines
                int x = xPos + xOffset + (slot->metrics.horiBearingX / 64);
                int y = face->size->metrics.y_ppem + yPos + yOffset - slot->bitmap_top;

                uint8_t r = pixel * fgColor.r / 255;
                uint8_t g = pixel * fgColor.g / 255;
                uint8_t b = pixel * fgColor.b / 255;

                // We need to do bounds checking before commiting the pixel write due to our transformations, or we
                // could write out-of-bounds of the texture's pixel array
                if (x < 0 || y < 0 || x >= surface->w || y >= surface->h)
                    continue;

                if (pixel != 0x00)
                {
                    // Get pixel location based on pitch
                    int pixelIdx = (y * surface->w) + x;

                    // Encode to 24-bit color
                    uint32_t encodedColor = (pixel << 24) | (r << 16) | (g << 8) | b;

                    // Draw to the pixel buffer
                    pixels[pixelIdx] = encodedColor;
                }

                totalWidth += slot->bitmap.width;
            }
        }

        // Increment x offset for the next character
        xOffset += slot->advance.x >> 6;
    }

    return totalWidth;
}

SDL_Texture* CreateText(SDL_Renderer *renderer, const char* txt, FT_Face fontFace, SDL_Color fgColor)
{
    SDL_Surface* tempSurface;
    SDL_Texture* finalTexture;

    int w = 0;
    for (int i = 0; i < strlen(txt); i++) {
        if (FT_Load_Char(fontFace, txt[i], FT_LOAD_DEFAULT) == 0) {
            w += (fontFace->glyph->advance.x >> 6); 
        }
    }
    int h = fontFace->size->metrics.height >> 6;

    tempSurface = SDL_CreateRGBSurface(
        0, w, h, 32, 
        0x00FF0000, //r
        0x0000FF00, //g
        0x000000FF, //b
        0xFF000000  //a
    );

    SDL_FillRect(tempSurface, NULL, 0);

    // Write the text pixels to the surface
    SetText(tempSurface, txt, fontFace, fgColor);

    // Derive the texture from the surface
    finalTexture = SDL_CreateTextureFromSurface(renderer, tempSurface);

    // We no longer need the surface, we only need it for texture creation
    SDL_FreeSurface(tempSurface);

    return finalTexture;
}
