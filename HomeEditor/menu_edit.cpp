#include <unistd.h>
#include <algorithm>
#include <vector>
#include <string>
#include <map>

#include <sqlite3.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "common.h"
#include "menu.h"
#include "menu_icon_select.h"
#include "sqlite.h"
#include "files.h"
#include "remount.h"

struct MenuItem {
	std::string titleId;
	std::string titleName;
	std::string metaDataPath;
	std::string parentalLevel;
	bool visible;
	std::string sortPriority;
	std::string dispLocation;
	bool canRemove;
	bool folderType;
	std::string parentFolderId;
	// For folders and items that act like folders
	bool hasContent = false;
	std::string contentCondition;
	// Keep track of whether the item is real or virtual
	bool isVirtual = false;
};

using TextureMap = std::map<std::string, SDL_Texture*>;

// Constants for tile positioning
const int pxtile = 200;
const int pxsidepad = 42;
const int tilepad = 5;
const int pxypos = 100;
const int selectboxy = 80;
const int pxfolderitemsyoffset = 60;

// Derivetives
const int padtile = pxtile + tilepad;
const int pxafterselected = pxsidepad + padtile + 2*pxtile + tilepad;
const int pxfolderitemsxoffset = pxtile / 2;

// Constants for options menu
const int optw = 640;
const int optx = FRAME_WIDTH - 640;
const int opty = 0;
const int opth = FRAME_HEIGHT;
const int optsize = 55;

const std::string rootFilter = 	"visible = '1' AND parentFolderId IS NULL AND (dispLocation & 1) > 0 "
								"ORDER BY sortPriority ASC, lastAccessTime DESC";

std::vector<SDL_Texture*> textEditorOptions;
std::vector<SDL_Texture*> textUsernames;
SDL_Texture* textSelect;

int userIndex = 0;

int callback(void *data, int argc, char **argv, char **colName) {
	auto* items = static_cast<std::vector<MenuItem>*>(data);

	auto newItem = MenuItem();

	if (argv[0] == NULL) {
		DEBUGLOG << "Entry invalid!";
		return 0;
	}

	newItem.titleId = 			argv[0];
	newItem.titleName = 		((argv[1] != NULL) ? argv[1] : "Inconnu");
	newItem.metaDataPath = 		((argv[2] != NULL) ? argv[2] : "/system_ex/app/NPXS20133/sce_sys");
	newItem.parentalLevel = 	((argv[3] != NULL) ? argv[3] : "0");
	newItem.visible = 			((argv[4] != NULL && *argv[4] == '1') ? true : false);
	newItem.sortPriority = 		((argv[5] != NULL) ? argv[5] : "100");
	newItem.dispLocation = 		((argv[6] != NULL) ? argv[6] : "5");
	newItem.canRemove = 		((argv[7] != NULL && *argv[7] == '1') ? true : false);
	newItem.folderType = 		((argv[8] != NULL && *argv[8] == '1') ? true : false);
	newItem.parentFolderId = 	((argv[9] != NULL) ? argv[9] : "");

	if (newItem.folderType) {
		const char* format_condition = 	"parentFolderId = %Q AND (dispLocation & 1) > 0 AND visible = '1' "
										"ORDER BY positionInFolder ASC";
		char* condition = sqlite3_mprintf(format_condition, newItem.titleId.c_str());
		newItem.contentCondition = condition;
		sqlite3_free(condition);
		newItem.hasContent = true;
	}
	// Library
	if (newItem.titleId == "NPXS20111") {
		newItem.contentCondition = 	"folderType = '0' AND (dispLocation & 4) > 0 AND visible = '1' "
									"ORDER BY titleName ASC";
		newItem.hasContent = true;
	}
	// TV & Video
	if (newItem.titleId == "NPXS20110") {
		newItem.contentCondition = 	"(dispLocation & 2) > 0 AND visible = '1' "
									"ORDER BY sortPriority ASC, lastAccessTime DESC";
		newItem.hasContent = true;
	}

	items->push_back(newItem);
	return 0;
}

int getMenu(std::string tableName, sqlite3* db, std::vector<MenuItem>& items, int& position, std::string folder, std::string filter) {
	const char* sql = 	"SELECT titleId, titleName, metaDataPath, parentalLevel, visible, "
						"sortPriority, dispLocation, canRemove, folderType, parentFolderId "
						"FROM %w WHERE %s ";
	char* finalSQL = sqlite3_mprintf(sql, tableName.c_str(), filter.c_str());

	// Empty the vector
	items = std::vector<MenuItem>();

	// Fill the vector up with all the menu items
	int rc = sqlite3_exec(db, finalSQL, callback, &items, NULL);
	sqlite3_free(finalSQL);

	// All items folder
	if (folder == "") {
		items.push_back(MenuItem());
		items.back().titleId = "VIRTUAL_ALL";
		items.back().titleName = "Tous les éléments";
		items.back().metaDataPath = APP_PATH "images/VIRTUAL_ALL.png";
		items.back().hasContent = true;
		items.back().contentCondition =	"1 = 1 ORDER BY titleName ASC";
		items.back().isVirtual = true;
	}
	// Safety
	if (items.empty()) {
		items.push_back(MenuItem());
		items.back().isVirtual = true;
	}
	position = std::clamp(position, 0, (int)items.size() - 1);

	return rc;
}

void getTextures(std::vector<std::string> userTables, sqlite3* db, TextureMap& titleMap, TextureMap& titleIdMap, TextureMap& iconMap) {
	std::vector<MenuItem> allItems;
	int dummy = 0;
	for (auto& table : userTables) {
		std::vector<MenuItem> userItems;
		getMenu(table, db, userItems, dummy, "", "1 = 1");
		allItems.insert(allItems.end(), userItems.begin(), userItems.end());
	}

	for (auto& item: allItems) {
		// Title texture
		if (titleMap[item.titleName] == NULL) {
			// Load the title texture
			titleMap[item.titleName] = CreateText(renderer, item.titleName.c_str(), largeFont, fgColor);
			if (titleMap[item.titleName] == NULL) {
				DEBUGLOG << "Text texture creation failed: %s\n", SDL_GetError();
			}
		}

		// TitleId texture
		if (titleIdMap[item.titleId] == NULL) {
			// Load the titleId texture
			titleIdMap[item.titleId] = CreateText(renderer, item.titleId.c_str(), smallFont, fgColor);
			if (titleIdMap[item.titleId] == NULL) {
				DEBUGLOG << "Text texture creation failed: %s\n", SDL_GetError();
			}
		}

		// Icon texture
		if (iconMap[item.metaDataPath] == NULL) {
			// Load the icon texture
			std::string iconPath;
			if (!item.isVirtual) {
				iconPath = item.metaDataPath + "/icon0.png";
			}
			else {
				iconPath = item.metaDataPath;
			}
			iconMap[item.metaDataPath] = pngToTexture(iconPath.c_str());
			if (iconMap[item.metaDataPath] == NULL) {
				DEBUGLOG << "Image texture creation failed: " << SDL_GetError();
			}
		}
	}
}

int setValue(std::string tableName, sqlite3*& db, std::string titleId, std::string valName, std::string value) {
	const char* sql = 	"UPDATE %w SET %w = '%q' "
						"WHERE titleId = '%q'";

	char* finalSQL = sqlite3_mprintf(sql, tableName.c_str(), valName.c_str(), value.c_str(), titleId.c_str());
	int rc = sqlite3_exec(db, finalSQL, NULL, NULL, NULL);
	sqlite3_free(finalSQL);

	return rc;
}

void multiSetValue(std::vector<std::string> tableNames, sqlite3*& db, std::string titleId, std::string valName, std::string value, int applyTo, int selectedUserIndex) {
	if (applyTo == 0) {
		setValue(tableNames.at(selectedUserIndex), db, titleId, valName, value);
	}
	if (applyTo == 1) {
		for (auto& tableName : tableNames) {
			setValue(tableName, db, titleId, valName, value);
		}
	}
	if (applyTo == 2) {
		for (int i = 0; i < tableNames.size(); i++) {
			if (i != selectedUserIndex) {
				setValue(tableNames.at(i), db, titleId, valName, value);
			}
		}
	}
}

void updateIcon(MenuItem item) {
	std::string imagePath = "";

	if (show_dialog(DIALOG_TYPE_YESNO, "Voulez-vous importer une image depuis une clé USB ?")) {
		show_message("Place ton image dans /ICONS/, puis appuie sur OK");
		for (int i = 0; i <= 7; i++) {
			std::vector<std::string> dirContents = listDirContents("/mnt/usb" + std::to_string(i) + "/ICONS/");
			if (!dirContents.empty()) {
				std::string iconName = icon_select_run("/mnt/usb" + std::to_string(i) + "/ICONS/", dirContents);
				if (iconName != "") {
					imagePath = "/mnt/usb" + std::to_string(i) + "/ICONS/" + iconName;
				}
				break;
			}
			else if (i == 7) {
				show_message("Impossible de trouver la nouvelle image");
			}
		}
	} 
	else {
		show_message("Place ton image dans /data/HomeEditor/icons/, puis appuie sur OK");
		std::vector<std::string> dirContents = listDirContents("/data/HomeEditor/icons/");
		if (!dirContents.empty()) {
			std::string iconName = icon_select_run("/data/HomeEditor/icons/", dirContents);
			if (iconName != "") {
				imagePath = "/data/HomeEditor/icons/" + iconName;
			}
		}
		else {
			show_message("Impossible de trouver la nouvelle image");
		}
	}
	if (imagePath != "") {
		// Image paths
		std::string iconPath = item.metaDataPath + "/icon0.png";
		std::string icon4kPath = item.metaDataPath + "/icon0_4k.png";

		int rc;
		int width, height, depth;

		// Check if icons exist
		bool iconExists = fileExists(iconPath.c_str());
		bool icon4kExists = fileExists(icon4kPath.c_str());

		bool doOverwrite = true;
		
		// Backup the original icon(s)
		if (iconExists) {
			rc = copyOperation(iconPath.c_str(), ("/data/HomeEditor/backups/auto/" + item.titleId + "_icon0.png.bak").c_str());
			if (rc != 0) {
				doOverwrite = false;
			}
		}
		if (icon4kExists) {
			rc = copyOperation(icon4kPath.c_str(), ("/data/HomeEditor/backups/auto/" + item.titleId + "_icon0_4k.png.bak").c_str());
			if (rc != 0) {
				doOverwrite = false;
			}
		}
		if (!doOverwrite) {
			if (show_dialog(DIALOG_TYPE_YESNO, "Échec de la sauvegarde du fichier original. Continuer quand même ?")) {
				doOverwrite = true;
			}
		}

		// Overwrite the icons
		if (doOverwrite) {
			// Load the image into memory
			uint8_t* imgData = stbi_load(imagePath.c_str(), &width, &height, &depth, 4);
			if (!imgData) {
				show_message("Impossible de charger la nouvelle image");
				return;
			}
			// Check if we can write to the path
			if (access(item.metaDataPath.c_str(), W_OK) != 0) {
				remount_rw("/system_ex");
			}
			// Write the icons to the destinations
			int rc1 = stbi_write_png(iconPath.c_str(), width, height, 4, imgData, width * 4);
			int rc2 = 1;
			if (icon4kExists) {
				rc2 = stbi_write_png(icon4kPath.c_str(), width, height, 4, imgData, width * 4);
			}
			// Notify the user
			if (rc1 != 0 && rc2 != 0) {
				notify_popup(NOTIF_ICON, "Réussi ! Redémarre la console pour voir les changements !");
			}	
			else {
				show_message("Échec du remplacement de l'icône. Elle est peut-être corrompue.");
			}
			// Clean up
			stbi_image_free(imgData);
		}
	}
}

void edit_init() {
	textEditorOptions.push_back(CreateText(renderer, "Modifier le nom", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Remplacer l'icône (tous les utilisateurs)", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Afficher / masquer", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Modifier l'ordre d'affichage", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, " ", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Modifier le contrôle parental", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Modifier l'emplacement d'affichage", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Autoriser / interdire la suppression", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, " ", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Appliquer uniquement à moi", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Appliquer à tous", smallFont, fgColor));
	textEditorOptions.push_back(CreateText(renderer, "Appliquer à tous sauf moi", smallFont, fgColor));

	textSelect = CreateText(renderer, "Sélectionner", smallFont, fgColor);

	// Get index of current user
	for (int i = 0; i < userIds.size(); i++) {
		if (userIds.at(i) == userId) {
			userIndex = i;
			break;
		}
	}

	// Username strings
	for (const auto& id : userIds) {
		char name[ORBIS_USER_SERVICE_MAX_USER_NAME_LENGTH + 1];
		memset(name, 0, sizeof(name));
		sceUserServiceGetUserName(id, name, sizeof(name));

		std::string username = "Utilisateur : " + std::string(name);
		textUsernames.push_back(CreateText(renderer, username.c_str(), smallFont, fgColor));
	}
}

void edit_clean() {
	for (auto& texture : textEditorOptions) {
		if (texture == NULL) {
			continue;
		}
		SDL_DestroyTexture(texture);
	}
	for (auto& texture : textUsernames) {
		if (texture == NULL) {
			continue;
		}
		SDL_DestroyTexture(texture);
	}
	if (textSelect != NULL) {
		SDL_DestroyTexture(textSelect);
	}
}

void edit_run() {
	int rc;

	std::vector<MenuItem> menuItems;
	std::vector<MenuItem> folderPreview;

	TextureMap titleMap;
	TextureMap titleIdMap;
	TextureMap iconMap;

	std::string itemFilter = rootFilter;

	int position = 1;
	std::string folder = "";
	bool isSelected = false;

	int optionPosition = 0;
	int applyTo = 0;

	bool unsavedChanges = false;

	sqlite3 *db;

	rc = openDatabase("/system_data/priv/mms/app.db", &db);
	if (rc != SQLITE_OK) {
		DEBUGLOG << "Failed to open database! " << sqlite3_errmsg(db);
		sqlite3_close(db);
		return;
	}
	rc = getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
	if (rc != SQLITE_OK) {
		DEBUGLOG << "Failed to get menu! " << sqlite3_errmsg(db);
		sqlite3_close(db);
		return;
	}

	init_loading_screen("Chargement des images...");
	// Load textures
	getTextures(userTables, db, titleMap, titleIdMap, iconMap);
	stop_loading_screen();

	SDL_Event event;

	while (true) {
		updateInputs();
		if (!isSelected) {
			if (buttonPressed(JSTICK_LEFT, true)) {
				position--;
			}
			if (buttonPressed(JSTICK_RIGHT, true)) {
				position++;
			}
			position = std::clamp(position, 0, (int)menuItems.size() - 1);
			if (buttonPressed(JSTICK_UP, true)) {
				if (folder != "") {
					itemFilter = rootFilter;
					getMenu(userTables.at(userIndex), db, menuItems, position, "", itemFilter);
					position = 0;
					for (int i = 0; i < menuItems.size(); i++) {
						if (menuItems.at(i).titleId == folder) {
							position = i;
							break;
						}
					}
					folder = "";
				}
			}
			if (buttonPressed(JSTICK_DOWN, true)) {
				if (menuItems.at(position).hasContent) {
					folder = menuItems.at(position).titleId;
					itemFilter = menuItems.at(position).contentCondition;
					getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
					position = 0;
				}
			}
			if (buttonPressed(JSTICK_L1, true)) {
				userIndex--;
				if (userIndex < 0) userIndex = userIds.size() - 1;
			}
			if (buttonPressed(JSTICK_R1, true)) {
				userIndex++;
				if (userIndex >= userIds.size()) userIndex = 0;
			}
			if (buttonPressed(JSTICK_L1, true) || buttonPressed(JSTICK_R1, true)) {
				position = 1;
				folder = "";
				itemFilter = rootFilter;
				getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
			}
			if (buttonPressed(JSTICK_CROSS, false)) {
				isSelected = true;
				optionPosition = 0;
				applyTo = 0;
			}
			if (
				buttonPressed(JSTICK_LEFT, true) || buttonPressed(JSTICK_RIGHT, true) ||
				buttonPressed(JSTICK_UP, true) || buttonPressed(JSTICK_DOWN, true) ||
				buttonPressed(JSTICK_L1, true) || buttonPressed(JSTICK_R1, true)
			) {
				// Get folder preview if it's a folder
				if (menuItems.at(position).hasContent) {
					int dummy = 0;
					getMenu(userTables.at(userIndex), db, folderPreview, dummy, menuItems.at(position).titleId, menuItems.at(position).contentCondition);
				}
			}
		}
		else {
			if (runContextMenu(optionPosition, textEditorOptions.size(), {4, 8}) && !menuItems.at(position).isVirtual) {
				switch (optionPosition) {
					// App Name
					case 0: {
						char buffer[64+1];
						snprintf(buffer, sizeof(buffer), "%s", menuItems.at(position).titleName.c_str());
						if (osk_dialog_get_text("Nouveau nom de l'application :", buffer, 64, userId)) {
							multiSetValue(userTables, db, menuItems.at(position).titleId, "titleName", buffer, applyTo, userIndex);
							// Update texture
							if (titleMap[menuItems.at(position).titleName] != NULL) {
								SDL_DestroyTexture(titleMap[menuItems.at(position).titleName]);
								titleMap[menuItems.at(position).titleName] = NULL;
							}
							getTextures(userTables, db, titleMap, titleIdMap, iconMap);
							// Update menu
							getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
						}	
						unsavedChanges = true;
						break;
					}
					// App Icon
					case 1: {
						updateIcon(menuItems.at(position));
						// Update texture
						if (iconMap[menuItems.at(position).metaDataPath] != NULL) {
							SDL_DestroyTexture(iconMap[menuItems.at(position).metaDataPath]);
							iconMap[menuItems.at(position).metaDataPath] = NULL;
						}
						getTextures(userTables, db, titleMap, titleIdMap, iconMap);
						break;
					}
					// App Visibility
					case 2: {
						multiSetValue(userTables, db, menuItems.at(position).titleId, "visible", 
						((menuItems.at(position).visible) ? "0" : "1"), applyTo, userIndex);
						// Update menu
						getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
						unsavedChanges = true;
						break;
					}
					// App Sort Priority
					case 3: {
						char buffer[16+1];
						snprintf(buffer, sizeof(buffer), "%s", menuItems.at(position).sortPriority.c_str());
						if (osk_dialog_get_text("Nouvelle priorité d'affichage :", buffer, 16, userId)) {
							multiSetValue(userTables, db, menuItems.at(position).titleId, "sortPriority", buffer, applyTo, userIndex);
							// Update menu
							getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
						}
						unsavedChanges = true;
						break;
					}
					// App Parental Level
					case 5: {
						char buffer[16+1];
						snprintf(buffer, sizeof(buffer), "%s", menuItems.at(position).parentalLevel.c_str());
						if (osk_dialog_get_text("Nouveau niveau de contrôle parental :", buffer, 16, userId)) {
							multiSetValue(userTables, db, menuItems.at(position).titleId, "parentalLevel", buffer, applyTo, userIndex);
							show_message("%s a maintenant le niveau de contrôle parental %s", menuItems.at(position).titleName.c_str(), buffer);
							// Update menu
							getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
						}
						unsavedChanges = true;
						break;
					}
					// App Display Location
					case 6: {
						unsigned int displayLocation = 0;
						if (show_dialog(DIALOG_TYPE_YESNO, "Afficher l'application sur l'écran d'accueil ?")) {
							displayLocation |= (1 << 0);
						}
						if (show_dialog(DIALOG_TYPE_YESNO, "Afficher l'application dans la bibliothèque ?")) {
							displayLocation |= (1 << 2);
						}
						if (show_dialog(DIALOG_TYPE_YESNO, "Afficher l'application dans « TV et Vidéo » ?")) {
							displayLocation |= (1 << 1);
						}
						multiSetValue(userTables, db, menuItems.at(position).titleId, "dispLocation", std::to_string(displayLocation), applyTo, userIndex);
						// Update menu
						getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
						unsavedChanges = true;
						break;
					}
					// App removability
					case 7: {
						if (menuItems.at(position).canRemove) {
							multiSetValue(userTables, db, menuItems.at(position).titleId, "canRemove", "0", applyTo, userIndex);
							show_message("%s ne peut plus être supprimée", menuItems.at(position).titleName.c_str());
						}
						else {
							multiSetValue(userTables, db, menuItems.at(position).titleId, "canRemove", "1", applyTo, userIndex);
							show_message("%s peut maintenant être supprimée", menuItems.at(position).titleName.c_str());
						}
						// Update menu
						getMenu(userTables.at(userIndex), db, menuItems, position, folder, itemFilter);
						unsavedChanges = true;
						break;
					}
					default: {
						applyTo = optionPosition - 9;
					}
				}
			}
		}
		if (buttonPressed(JSTICK_CIRCLE, false)) {
			if (!isSelected) {
				if (!unsavedChanges || show_dialog(DIALOG_TYPE_YESNO, "Voulez-vous vraiment quitter ? Les modifications non enregistrées seront perdues.")) {
					// Clean up
					for (auto& pair : titleMap) {
						if (pair.second != NULL) {
							SDL_DestroyTexture(pair.second);
						}
					}
					for (auto& pair : iconMap) {
						if (pair.second != NULL) {
							SDL_DestroyTexture(pair.second);
						}
					}
					sqlite3_close(db);

					return;
				}
			}
			else {
				isSelected = false;
			}
		}
		if (buttonPressed(JSTICK_TRIANGLE, false)) {
			bool doOverwrite = true;

			// Backup the original app db
			DEBUGLOG << "Starting copy...";
			rc = copyOperation("/system_data/priv/mms/app.db", "/data/HomeEditor/backups/auto/autobackup.bak");
			DEBUGLOG << "Copy finished with code: " << rc;
			if (rc != 0) {
				DEBUGLOG << "Copy failed!";
				doOverwrite = false;
				if (show_dialog(DIALOG_TYPE_YESNO, "Échec de la sauvegarde du fichier original. Continuer quand même ?")) {
					doOverwrite = true;
				}
			}
			if (doOverwrite) {
				// Write the new app db
				rc = writeDatabase("/system_data/priv/mms/app.db", db);
				if (rc != 0) {
					DEBUGLOG << "Échec de l'écriture de la base de données";
					show_message("Échec de l'écriture de la base de données");

					if (rc == -1) {
						show_message("Le fichier app.db est peut-être endommagé.");
					}
				}
				if (rc == 0) {
					notify_popup(NOTIF_ICON, "Écran d'accueil modifié !");
					unsavedChanges = false;
				}
			}
		}

		// Render stuff
		SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
		SDL_RenderClear(renderer);

		// Display the editor
		// First tile, only display if position >= 1
		if (position >= 1) {
			drawTexture(iconMap[menuItems.at(position - 1).metaDataPath], pxsidepad, pxypos, pxtile, pxtile);
		}
		// Always display middle tile
		drawTexture(iconMap[menuItems.at(position).metaDataPath], pxsidepad + padtile, pxypos, 2*pxtile, 2*pxtile);

		// Only display if the item exists
		for (int i = 1; i <= 6; i++) {
			if (position + i >= menuItems.size()) {
				break;
			}
			drawTexture(
				iconMap[menuItems.at(position + i).metaDataPath],
				pxafterselected + padtile * (i-1), //x
				pxypos, // y
				pxtile, pxtile
			);
		}

		// Only display folder contents below if a folder is selected
		if (menuItems.at(position).hasContent) {
			for (int i = 0; i < 8; i++) {
				if (i >= folderPreview.size()) {
					break;
				}
				drawTexture(
					iconMap[folderPreview.at(i).metaDataPath],
					pxsidepad + padtile + pxfolderitemsxoffset + padtile * i, // x
					pxypos + 2*pxtile + selectboxy + pxfolderitemsyoffset, // y
					pxtile, pxtile
				);
			}
		}

		// Display the name and titleId of the app
		drawTexture(titleMap[menuItems.at(position).titleName], pxafterselected + 15, pxypos + 2*pxtile - 5);
		drawTexture(titleIdMap[menuItems.at(position).titleId], pxafterselected + 15, pxypos + 2*pxtile + 75);

		// Display the tooltips
		drawGlyph(glyphSheet, GLYPH_CIRCLE, 15, 1000, 64);
		drawTexture(textBack, 90, 1005);

		drawGlyph(glyphSheet, GLYPH_TRIANGLE, 200, 1000, 64);
		drawTexture(textSaveChanges, 275, 1005);

		// Display the username and switch user tooltip
		drawTexture(textUsernames.at(userIndex), 45, 20);

		drawGlyph(glyphSheet, GLYPH_L1, FRAME_WIDTH - 229 - 195, 15, 64);
		drawGlyph(glyphSheet, GLYPH_R1, FRAME_WIDTH - 229 - 120, 15, 64);
		drawTexture(textSwitchUsers, FRAME_WIDTH - 229 - 45, 20);

		// "Sélectionner" textbox and menu
		drawRectangle(
			pxsidepad + padtile, pxypos + 2*pxtile, 2*pxtile, selectboxy, 
			(isSelected) ? selectedColor : transparentColor
		);
		// Display the "Sélectionner" text
		drawTexture(textSelect, pxsidepad + padtile + pxtile - 54, pxypos + 2*pxtile + selectboxy / 2 - 25);

		if (isSelected) {
			// Draw menu backbround
			drawRectangle(optx, opty, optw, opth, optionsMenuColor);

			// Highlight the selected option
			SDL_SetTextureAlphaMod(textEditorOptions.at(9), (applyTo == 0) ? 255 : 128);
			SDL_SetTextureAlphaMod(textEditorOptions.at(10), (applyTo == 1) ? 255 : 128);
			SDL_SetTextureAlphaMod(textEditorOptions.at(11), (applyTo == 2) ? 255 : 128);

			drawContextMenu(textEditorOptions, selectMarker, optionPosition, optx + 40, opty + 40, 20, 10);
		}

		SDL_RenderPresent(renderer);
	}
}