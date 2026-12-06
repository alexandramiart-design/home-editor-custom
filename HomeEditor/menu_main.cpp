#include <vector>

#include "common.h"
#include "menu.h"
#include "menu_main.h"
#include "menu_edit.h"
#include "menu_backups.h"
#include "sqlite.h"

std::vector<SDL_Texture*> textMainOptions;

void main_init() {
	textMainOptions.push_back(CreateText(renderer, "Ouvrir l'éditeur", smallFont, fgColor));
	textMainOptions.push_back(CreateText(renderer, "Sauvegardes", smallFont, fgColor));
	textMainOptions.push_back(CreateText(renderer, "Reconstruire la base de données", smallFont, fgColor));
	textMainOptions.push_back(CreateText(renderer, " ", smallFont, fgColor));
	textMainOptions.push_back(CreateText(renderer, "Quitter", smallFont, fgColor));
}

void main_clean() {
    for (auto& texture : textMainOptions) {
		if (texture == NULL) {
            continue;
        }
        SDL_DestroyTexture(texture);
	}
}

void main_run() {
    int optionPosition = 0;

    SDL_Event event;

    while (true) {
        updateInputs();
        if (runContextMenu(optionPosition, textMainOptions.size(), {3})) {
            switch (optionPosition) {
                case 0: {
                    edit_run();
                    break;
                }
                case 1: {
                    backups_run();
                    break;
                }
                case 2: {
                    rebuildDatabase(userTables);
                    break;
                }
                case 4: {
                    return;
                    break;
                }
                default: {
                    show_message("Quoi ?!");
                }
            }
        }

        // Render stuff
        SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    	SDL_RenderClear(renderer);
		
        drawContextMenu(textMainOptions, selectMarker, optionPosition, 40, 40, 20, 10);
		
		SDL_RenderPresent(renderer);
    }
}