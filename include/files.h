#pragma once

int copyOperation(const char* sourcePath, const char* destinationPath);
bool fileExists(const char* path);
bool isDir(const char* path);
std::vector<std::string> listDirContents(std::string path);