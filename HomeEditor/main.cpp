#include <stdio.h>
#include <sstream>
#include <vector>
#include <sys/stat.h>
#include <string>
#include <iomanip>

#include <SDL2/SDL.h>

#include <libjbc.h>

#include "common.h"

#define STB_IMAGE_IMPLEMENTATION

#include "menu.h"
#include "menu_main.h"
#include "menu_edit.h"
#include "menu_backups.h"

#include <orbis/UserService.h>
#include <orbis/SystemService.h>
#include <orbis/Sysmodule.h>
#include <orbis/ImeDialog.h>
#include <orbis/CommonDialog.h>

std::stringstream debugLogStream;

// Jailbreak creds
static jbc_cred originalCred;
static jbc_cred jailbreakCred;

std::vector<OrbisUserServiceUserId> getAllUsers() {
	alignas(16) OrbisUserServiceRegisteredUserIdList userIdList = {};

	sceUserServiceGetRegisteredUserIdList(&userIdList);
	std::vector<OrbisUserServiceUserId> userIds;

	for (int i = 0; i < ORBIS_USER_SERVICE_MAX_REGISTER_USERS; i++) {
		if (userIdList.userId[i] == ORBIS_USER_SERVICE_USER_ID_INVALID) {
			break;
		}
		userIds.push_back(userIdList.userId[i]);
	}
	return userIds;
}

std::string userTable(OrbisUserServiceUserId userId) {
	std::stringstream tableName;
	tableName << "tbl_appbrowse_" << std::setfill('0') << std::setw(10) << userId;

	return tableName.str();
}

void exit() {
	jbc_set_cred(&originalCred);
	sceSystemServiceLoadExec("exit", NULL);
}

int main()
{
	int rc = 0;
	
	// No buffering
    setvbuf(stdout, NULL, _IONBF, 0);

	// Initialize dialog related things
	DEBUGLOG << "Initializing dialog moudles...";
	if (sceSysmoduleLoadModule(ORBIS_SYSMODULE_MESSAGE_DIALOG) < 0 ||
		sceSysmoduleLoadModule(ORBIS_SYSMODULE_IME_DIALOG) < 0)
	{
		DEBUGLOG << "Failed to load dialog!";
		for (;;);
	}
	if (sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_COMMON_DIALOG) < 0 ||
		sceCommonDialogInitialize() < 0)
	{
		DEBUGLOG << "Failed to init CommonDialog!";
		for (;;);
	}

	// Initialize SDL2
	DEBUGLOG << "Initializing SDL...";
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) != 0) {
		DEBUGLOG << "Could not initialize SDL: " << SDL_GetError();
		for (;;);
	}

	// Initialize TTF
    DEBUGLOG << "Initializing TTF";
    if (sceSysmoduleLoadModule(ORBIS_SYSMODULE_FREETYPE_OL) < 0)
    {
        DEBUGLOG << "Failed to load freetype module: " << std::string(strerror(errno));
        for (;;);
    }

    // Finally initialize freetype
    if (FT_Init_FreeType(&ftLib) < 0)
    {
		DEBUGLOG << "Failed to initialize freetype";
        for (;;);
    }

    DEBUGLOG << "Initializing fonts...";
	const char* robotoPath = "/app0/assets/fonts/Roboto-Regular.ttf";
    if (!InitFont(&smallFont, robotoPath, SMALL_TEXT))
    {
        DEBUGLOG << "Failed to initialize small font!";
        for (;;);
    }
	if (!InitFont(&largeFont, robotoPath, LARGE_TEXT))
    {
        DEBUGLOG << "Failed to initialize large font!";
        for (;;);
    }
	if (!InitFont(&headerFont, robotoPath, HEADER_TEXT))
    {
        DEBUGLOG << "Failed to initialize header font!";
        for (;;);
    }

	// Create the window
	DEBUGLOG << "Creating window...";
	window = SDL_CreateWindow("main", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, FRAME_WIDTH, FRAME_HEIGHT, 0);
	if (!window) {
		DEBUGLOG << "Could not create window: " << SDL_GetError();
		for (;;);
	}

	// Create the renderer
	DEBUGLOG << "Creating renderer...";
	renderer = SDL_CreateRenderer(window, 0, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!renderer) {
		DEBUGLOG << "Could not create renderer: " << SDL_GetError();
		for (;;);
	}

	input_init();

	// Set-up jailbreak creds
	jbc_get_cred(&originalCred);
	jailbreakCred = originalCred;
	jbc_jailbreak_cred(&jailbreakCred);

	DEBUGLOG << "Switching to jailbroken creds...";
	jbc_set_cred(&jailbreakCred);

	// Save the user's ID
	sceUserServiceGetInitialUser(&userId);

	DEBUGLOG << "Getting user ids";
	userIds = getAllUsers();
	for (const auto& id : userIds) {
		DEBUGLOG << "Registered user ID: " << id;
		userTables.push_back(userTable(id));
	}

	atexit(exit);

	// Create all dirs
	mkdir("/data/HomeEditor", 0777);
	mkdir("/data/HomeEditor/icons", 0777);
	mkdir("/data/HomeEditor/backups", 0777);
	mkdir("/data/HomeEditor/backups/auto", 0777);

	// Initialize menu's
	main_init();
	edit_init();
	backups_init();

	// Tooltip strings
	textBack = CreateText(renderer, "Retour", smallFont, fgColor);
	textSaveChanges = CreateText(renderer, "Enregistrer les modifications", smallFont, fgColor);
	textSwitchUsers = CreateText(renderer, "Changer d'utilisateur", smallFont, fgColor);

	// Textures
	selectMarker = pngToTexture(APP_PATH "images/pointer.png");
	glyphSheet = pngToTexture(APP_PATH "images/glyphs.png");

	// Hide the splash screen
	sceSystemServiceHideSplashScreen();

	// Run the main menu
	main_run();

	// Clean up
	main_clean();
	backups_clean();
	edit_clean();

	SDL_DestroyTexture(textSaveChanges);
	SDL_DestroyTexture(textSwitchUsers);

	SDL_DestroyTexture(selectMarker);
	SDL_DestroyTexture(glyphSheet);

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return 0;
}
