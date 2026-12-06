#include <vector>
#include <string>

#include <SDL2/SDL.h>

#include "common.h"
#include "menu.h"

void icon_select_clean(std::vector<SDL_Texture*>& textIconOptions, std::vector<SDL_Texture*>& iconTextures) {
	for (auto& texture : textIconOptions) {
		if (texture == NULL) {
			continue;
		}
		SDL_DestroyTexture(texture);
	}
	for (auto& texture : iconTextures) {
		if (texture == NULL) {
			continue;
		}
		SDL_DestroyTexture(texture);
	}
}

std::string icon_select_run(std::string folder, std::vector<std::string> items) {
	std::vector<SDL_Texture*> textIconOptions;
	std::vector<SDL_Texture*> iconTextures;

	// Display a loading screen
	init_loading_screen("Chargement des images...");

	for (const auto& item : items) {
		// Text Texture
		textIconOptions.push_back(CreateText(renderer, item.c_str(), smallFont, fgColor));
		// Icon Texture
		iconTextures.push_back(pngToTexture((folder + item).c_str()));
	}

	stop_loading_screen();

	int optionPosition = 0;

	SDL_Event event;

	while (true) {
		updateInputs();
		if (runContextMenu(optionPosition, textIconOptions.size(), {})) {
			icon_select_clean(textIconOptions, iconTextures);
			return items.at(optionPosition);
		}
		if (buttonPressed(JSTICK_CIRCLE, false)) {
			icon_select_clean(textIconOptions, iconTextures);
			return "";
		}

		// Render stuff
		SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    	SDL_RenderClear(renderer);

		drawScrollMenu(textIconOptions, selectMarker, optionPosition, 40, 40, 20, 10, 13, 15);

		drawTexture(iconTextures.at(optionPosition), FRAME_WIDTH - 500, FRAME_HEIGHT - 500, 400, 400);

		// Display the tooltip
		drawGlyph(glyphSheet, GLYPH_CIRCLE, 15, 1000, 64);
		drawTexture(textBack, 90, 1005);

		SDL_RenderPresent(renderer);
	}
}