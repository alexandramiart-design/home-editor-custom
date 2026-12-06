#include <vector>

#include "common.h"
#include "menu.h"
#include "files.h"

struct BackupFile {
	std::string filePath;
	std::string fileName;
};

std::vector<SDL_Texture*> textBackupOptions;

void updateBackups(std::vector<BackupFile>& backupFiles, std::vector<SDL_Texture*>& textBackupOptions) {
	while (textBackupOptions.size() > 4) {
		SDL_DestroyTexture(textBackupOptions.back());
		textBackupOptions.pop_back();
	}

	backupFiles = std::vector<BackupFile>();
	std::vector<std::string> backupFilenames = listDirContents("/data/HomeEditor/backups/");

	if (fileExists("/data/HomeEditor/backups/auto/autobackup.bak")) {
		BackupFile backupFile;
		backupFile.fileName = "autobackup.bak";
		backupFile.filePath = "/data/HomeEditor/backups/auto/autobackup.bak";

		textBackupOptions.push_back(CreateText(renderer, "Automatic Backup", smallFont, fgColor));
		backupFiles.push_back(backupFile);
	}

	for (const auto& filename : backupFilenames) {
		if (!isDir(("/data/HomeEditor/backups/" + filename).c_str())) {
			BackupFile backupFile;
			backupFile.fileName = filename;
			backupFile.filePath = "/data/HomeEditor/backups/" + filename;

			textBackupOptions.push_back(CreateText(renderer, filename.c_str(), smallFont, fgColor));
			backupFiles.push_back(backupFile);
		}
	}
}

void backups_init() {
    textBackupOptions.push_back(CreateText(renderer, "Create backup", smallFont, fgColor));
	textBackupOptions.push_back(CreateText(renderer, "Restore backup", smallFont, fgColor));
	textBackupOptions.push_back(CreateText(renderer, "Delete backup", smallFont, fgColor));
	textBackupOptions.push_back(CreateText(renderer, " ", smallFont, fgColor));
}

void backups_clean() {
    for (auto& texture : textBackupOptions) {
        if (texture == NULL) {
            continue;
        }
        SDL_DestroyTexture(texture);
    }
}

void backups_run() {
    std::vector<BackupFile> backupFiles;

    updateBackups(backupFiles, textBackupOptions);

    int optionPosition = 0;
    int selectedBackup = 0;

    SDL_Event event;

    while (true) {
        updateInputs();
        if (runContextMenu(optionPosition, textBackupOptions.size(), {3})) {
            switch (optionPosition) {
                case 0: {
                    char backupNameBuffer[128+1] = {};
                    if (osk_dialog_get_text("Enter backup name:", backupNameBuffer, 128, userId)) {
                        std::string backupName = backupNameBuffer;
                        if (copyOperation("/system_data/priv/mms/app.db", ("/data/HomeEditor/backups/" + backupName + ".bak").c_str()) == 0) {
                            updateBackups(backupFiles, textBackupOptions);
                            optionPosition = 0;
                            selectedBackup = 0;
                        }
                        else {
                            show_message("Failed to create backup.");
                        }
                    }
                    break;
                }
                case 1: {
                    if (selectedBackup >= backupFiles.size()) {
                        show_message("No backup selected!");
                        break;
                    }
                    if (show_dialog(DIALOG_TYPE_YESNO, ("Are you sure you want to restore " + backupFiles.at(selectedBackup).fileName + "?").c_str())) {
                        if (copyOperation(backupFiles.at(selectedBackup).filePath.c_str(), "/system_data/priv/mms/app.db") == 0) {
                            notify_popup(NOTIF_ICON, "Backup restored!");
                        }
                        else {
                            show_message("Failed to restore backup!");
                        }
                    }
                    break;
                }
                case 2: {
                    if (selectedBackup >= backupFiles.size()) {
                        show_message("No backup selected!");
                        break;
                    }
                    if (show_dialog(DIALOG_TYPE_YESNO, ("Are you sure you want to delete " + backupFiles.at(selectedBackup).fileName + "?").c_str())) {
                        if (remove(backupFiles.at(selectedBackup).filePath.c_str()) == 0) {
                            updateBackups(backupFiles, textBackupOptions);
                            optionPosition = 0;
                            selectedBackup = 0;
                        }
                        else {
                            show_message("Failed to delete backup!");
                        }
                    }
                    break;
                }
                default: {
                    selectedBackup = optionPosition - 4;
                }
            }
        }
        if (buttonPressed(JSTICK_CIRCLE, false)) {
            // Clean up
            while (textBackupOptions.size() > 4) {
                SDL_DestroyTexture(textBackupOptions.back());
                textBackupOptions.pop_back();
            }
            return;
        }

        // Render stuff
        SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    	SDL_RenderClear(renderer);

        for (int i = 4; i < textBackupOptions.size(); i++) {
            SDL_SetTextureAlphaMod(textBackupOptions.at(i), (i - 4 == selectedBackup) ? 255 : 128);
        }

        drawScrollMenu(textBackupOptions, selectMarker, optionPosition, 40, 40, 20, 10, 13, 15);

        // Display the tooltip
        drawGlyph(glyphSheet, GLYPH_CIRCLE, 15, 1000, 64);
        drawTexture(textBack, 90, 1005);

        SDL_RenderPresent(renderer);
    }
}