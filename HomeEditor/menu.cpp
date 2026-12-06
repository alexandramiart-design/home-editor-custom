#include <vector>
#include <algorithm>

#include "common.h"
#include "menu.h"

SDL_Texture* pngToTexture(const char* path) {
	int width, height, depth;

	unsigned char* pngData = stbi_load(path, &width, &height, &depth, 4);
	if (!pngData) {
		DEBUGLOG << "Failed to load image: " << stbi_failure_reason();
		return NULL;
	}
	SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(
		pngData, width, height, 32, width * 4, SDL_PIXELFORMAT_RGBA32
	);
	SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);

	SDL_FreeSurface(surface);
	stbi_image_free(pngData);

	return texture;
}

SDL_Texture* resizeTexture(SDL_Texture* texture, int width, int height) {
	SDL_Texture* newTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, width, height);
	if (!newTexture) {
		DEBUGLOG << "Failed to create texture: " << SDL_GetError();
		return NULL;
	}

	SDL_SetRenderTarget(renderer, newTexture);

	SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
	SDL_RenderClear(renderer);

	SDL_Rect dest = { 0, 0, width, height };
	SDL_RenderCopy(renderer, texture, NULL, &dest);

	SDL_SetRenderTarget(renderer, NULL);

	return newTexture;
}

void drawRectangle(int x, int y, int w, int h, SDL_Color color) {
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
	SDL_Rect rect = { x, y, w, h };
	SDL_RenderFillRect(renderer, &rect);
}

void drawTexture(SDL_Texture*& texture, int x, int y) {
	if (texture != NULL) {
		SDL_Rect rect { x, y };
		SDL_QueryTexture(texture, NULL, NULL, &rect.w, &rect.h);
		SDL_RenderCopy(renderer, texture, NULL, &rect);
	}
}

void drawTexture(SDL_Texture*& texture, int x, int y, int w, int h) {
	SDL_Rect rect { x, y, w, h };
	if (texture != NULL) {
		SDL_RenderCopy(renderer, texture, NULL, &rect);
	}
}

void drawGlyph(SDL_Texture*& texture, int glyph, int x, int y, int size) {
	SDL_Rect destRect { x, y, size, size };
	SDL_Rect srcRect { (glyph % 12) * 64, glyph / 12 * 64, 64, 64 };
	SDL_RenderCopy(renderer, texture, &srcRect, &destRect);
}

void drawContextMenu(std::vector<SDL_Texture*>& textTextures, SDL_Texture* pointerTexture, int position, int startx, int starty, int xPadding, int yPadding) {
	int y = starty;
	int pointerWidth = 0;
	int addY = 0;

	SDL_QueryTexture(pointerTexture, NULL, NULL, &pointerWidth, NULL);

	for (int i = 0; i < textTextures.size(); i++) {
		if (i == position) {
			drawTexture(pointerTexture, startx, y + 8);
		}
		drawTexture(textTextures.at(i), startx + pointerWidth + xPadding, y);

		SDL_QueryTexture(textTextures.at(i), NULL, NULL, NULL, &addY);
		y += addY + yPadding;
	}
}

void drawScrollMenu(std::vector<SDL_Texture*>& textTextures, SDL_Texture* pointerTexture, int position, int startx, int starty, int xPadding, int yPadding, int maxAbove, int maxShow) {
	int y = starty;
	int pointerWidth = 0;
	int addY = 0;

	int offset = position - maxAbove;
	if (offset < 0) offset = 0;

	int totalEntriesToShow = std::min<int>(maxShow, textTextures.size() - offset);

	SDL_QueryTexture(pointerTexture, NULL, NULL, &pointerWidth, NULL);

	for (int i = 0; i < totalEntriesToShow; i++) {
		if (i + offset == position) {
			drawTexture(pointerTexture, startx, y + 8);
		}
		drawTexture(textTextures.at(i + offset), startx + pointerWidth + xPadding, y);
		SDL_QueryTexture(textTextures.at(i + offset), NULL, NULL, NULL, &addY);
		y += addY + yPadding;
	}
}

bool runContextMenu(int& position, int numOptions, std::vector<int> skipOptions) {
	int direction = 0;

	if (buttonPressed(JSTICK_UP, true)) {
		direction = -1;
	}
	if (buttonPressed(JSTICK_DOWN, true)) {
		direction = 1;
	}
	if (direction != 0) {
		position += direction;
		while (std::find(skipOptions.begin(), skipOptions.end(), position) != skipOptions.end()) {
			position += direction;
		}
	}

	if (position < 0) position = numOptions - 1;
	if (position > numOptions - 1) position = 0;

	return buttonPressed(JSTICK_CROSS, false);
}