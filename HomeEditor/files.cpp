#include <sys/stat.h>
#include <dirent.h>
#include <vector>
#include <string>

#include "common.h"

int copyOperation(const char* sourcePath, const char* destinationPath) {
	int result = 1;

	// File handles
	FILE* source = NULL;
	FILE* destination = NULL;

	// Open the source
	DEBUGLOG << "Opening " << sourcePath << "..."; 
	source = fopen(sourcePath, "rb");
	// Open the destination
	DEBUGLOG << "Opening " << destinationPath << "..."; 
	destination = fopen(destinationPath, "wb");

	if (!source || !destination) {
		DEBUGLOG << "Failed to open " << ((!source) ? "src" : "dest") << " file!";
		goto error;
	}

	uint8_t buffer[4096];

	// Copy the file
	DEBUGLOG << "Copying file...";
	size_t bytesRead;
	while ((bytesRead = fread(buffer, 1, sizeof(buffer), source)) > 0) {
		if (fwrite(buffer, 1, bytesRead, destination) != bytesRead) {
			DEBUGLOG << "Copy failed";
			goto error;
		}
	}
	if (ferror(source)) {
		DEBUGLOG << "Read error";
		goto error;
	}

	result = 0;

	error:
	// Close the files
	DEBUGLOG << "Closing files...";
	if (source) fclose(source);
	if (destination) fclose(destination);

	return result;
}

bool fileExists(const char* path) {
	FILE* file;
	file = fopen(path, "r");
	if (file) {
		fclose(file);
		return true;
	}
	else {
		return false;
	}
}

bool isDir(const char* path) {
	struct stat pathStat;
	if (stat(path, &pathStat) != 0) {
		return false;
	}
	return S_ISDIR(pathStat.st_mode);
}

std::vector<std::string> listDirContents(std::string path) {
	std::vector<std::string> items;

	struct dirent* entry;
	DIR* dir = opendir(path.c_str());
	if (dir == NULL) {
		return {};
	}
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
			continue; 
    	}
		items.push_back(entry->d_name);
	}

	closedir(dir);
	return items;
}