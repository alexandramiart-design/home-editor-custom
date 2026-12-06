#pragma once

#include "stb_image.h"

#include <SDL2/SDL.h>
#include "TTF.h"
#include <input.h>

#include <orbis/UserService.h>


// Dimensions
#define FRAME_WIDTH		1920
#define FRAME_HEIGHT	1080
#define FRAME_DEPTH		4

// Menu names
#define MAIN_MENU 		0
#define EDIT_MENU		1
#define SETTINGS_MENU 	2
#define BACKUPS_MENU	3

// Font Sizes
#define SMALL_TEXT 		40
#define LARGE_TEXT 		70
#define HEADER_TEXT 	100

// Joystick buttons
#define JSTICK_CROSS 	0
#define JSTICK_CIRCLE 	1
#define JSTICK_SQUARE 	2
#define JSTICK_TRIANGLE 3
#define JSTICK_LEFT 	15
#define JSTICK_RIGHT 	16
#define JSTICK_UP 		13
#define JSTICK_DOWN		14
#define JSTICK_L1 		4
#define JSTICK_R1 		5

// Glyph map
#define GLYPH_CROSS		125
#define GLYPH_CIRCLE	139
#define GLYPH_TRIANGLE	109
#define GLYPH_L1 		75
#define GLYPH_R1 		79

// Colors
inline SDL_Color bgColor = { 50, 0, 170, 255 };
inline SDL_Color fgColor = { 255, 255, 255, 255 };
inline SDL_Color transparentColor = { 74, 30, 180, 255 };
inline SDL_Color selectedColor = { 90, 50, 187, 255 };
inline SDL_Color optionsMenuColor = { 0, 0, 0, 255 };

// SDL
inline SDL_Window* window;
inline SDL_Renderer* renderer;

// Fonts
inline FT_Face smallFont;
inline FT_Face largeFont;
inline FT_Face headerFont;

// Tooltips
inline SDL_Texture* textBack;
inline SDL_Texture* textSaveChanges;
inline SDL_Texture* textSwitchUsers;

// Textures
inline SDL_Texture* selectMarker;
inline SDL_Texture* glyphSheet;

// User
inline int32_t userId;
inline std::vector<OrbisUserServiceUserId> userIds;
inline std::vector<std::string> userTables;

SDL_Texture* pngToTexture(const char* path);
SDL_Texture* resizeTexture(SDL_Texture* texture, int width, int height);
void drawRectangle(int x, int y, int w, int h, SDL_Color color);
void drawTexture(SDL_Texture*& texture, int x, int y);
void drawTexture(SDL_Texture*& texture, int x, int y, int w, int h);
void drawGlyph(SDL_Texture*& texture, int glyph, int x, int y, int size);

void drawContextMenu(std::vector<SDL_Texture*>& textTextures, SDL_Texture* pointerTexture, int position, int startx, int starty, int xPadding, int yPadding);
void drawScrollMenu(std::vector<SDL_Texture*>& textTextures, SDL_Texture* pointerTexture, int position, int startx, int starty, int xPadding, int yPadding, int maxAbove, int maxShow);
bool runContextMenu(int& position, int numOptions, std::vector<int> skipOptions);