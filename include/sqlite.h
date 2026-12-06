#pragma once

#include <sqlite3.h>

int openDatabase(const char* sourcePath, sqlite3 **db);
int writeDatabase(const char* destPath, sqlite3 *db);
void rebuildDatabase(std::vector<std::string> tableNames);