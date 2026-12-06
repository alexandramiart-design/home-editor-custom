#pragma once

#include <proto-include.h>
#include <SDL2/SDL.h>

extern FT_Library ftLib;

bool InitFont(FT_Face* face, const char* fontPath, int fontSize);
int SetText(SDL_Surface* surface, const char* txt, FT_Face face, SDL_Color fgColor);
SDL_Texture* CreateText(SDL_Renderer* renderer, const char* txt, FT_Face fontFace, SDL_Color fgColor);
