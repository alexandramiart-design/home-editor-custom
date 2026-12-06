#include <vector>
#include <string>
#include <map>
#include <sys/stat.h>

#include <sqlite3.h>

#include "common.h"
#include "files.h"
#include "sfo.h"

int openDatabase(const char* sourcePath, sqlite3 **db) {
	FILE* source;
	long dbSize;
	unsigned char* buffer;

	// Open the source db
	DEBUGLOG << "Opening source db...";
	source = fopen(sourcePath, "rb");
	if (!source) {
		DEBUGLOG << "Could not open the source db!";
		return 1;
	}

	// Get the size of the db
	fseek(source, 0, SEEK_END);
	dbSize = ftell(source);
	rewind(source);

	// Make a buffer large enough to fit the db
	DEBUGLOG << "Allocating memory and creating buffer...";
	buffer = (unsigned char*)sqlite3_malloc64(dbSize);
	if (buffer == NULL) {
		fclose(source);
		DEBUGLOG << "Could not allocate memory for buffer!";
		return 1;
	}

	// Copy the db to the buffer
	DEBUGLOG << "Reading source db to buffer...";
	fread(buffer, 1, dbSize, source);
	fclose(source);

	int rc;

	// Open an in-memory db
	DEBUGLOG << "Opening in-memory db...";
	rc = sqlite3_open(":memory:", db);
	if (rc != SQLITE_OK) {
		sqlite3_close(*db);
		DEBUGLOG << "Could not open in-memory database: " << sqlite3_errstr(rc);

		return rc;
	}

	// Deserialize the db from the buffer
	DEBUGLOG << "Deserializing...";
	rc = sqlite3_deserialize(
		*db,
		"main",
		buffer,
		dbSize,
		dbSize,
		SQLITE_DESERIALIZE_FREEONCLOSE | SQLITE_DESERIALIZE_RESIZEABLE
	);

	if (rc != SQLITE_OK) {
		sqlite3_close(*db);
		DEBUGLOG << "Could not deserialize database: " << sqlite3_errstr(rc);
	}

	return rc;
}

int writeDatabase(const char* destPath, sqlite3 *db) {
	sqlite3_int64 dbSize;

	unsigned char* buffer = sqlite3_serialize(db, "main", &dbSize, 0);
	if (buffer == NULL) {
		DEBUGLOG << "Could not serialize database!";
		return 1;
	}

	FILE* dest = fopen(destPath, "wb");
	if (dest == NULL) {
		DEBUGLOG << "Could not open destination file!";
		sqlite3_free(buffer);
		return 1;
	}

	if (fwrite(buffer, 1, dbSize, dest) != dbSize) {
		DEBUGLOG << "Could not write to destination file!";
		sqlite3_free(buffer);
		fclose(dest);
		return -1;
	}

	fclose(dest);
	sqlite3_free(buffer);

	return 0;
}

void rebuildDatabase(std::vector<std::string> tableNames) {
	sqlite3 *db;

	if (openDatabase("/system_data/priv/mms/app.db", &db) != 0) {
		return;
	}

	std::vector<std::string> folderContents = listDirContents("/user/app/");
	if (folderContents.empty()) {
		return;
	}

	const char* sql = 	"INSERT OR IGNORE INTO %w ("
						"titleId, contentId, titleName, metaDataPath, lastAccessTime,"
						"contentStatus, onDisc, parentalLevel, visible, sortPriority,"
						"pathInfo, lastAccessIndex, dispLocation, canRemove, category,"
						"contentType, pathInfo2, presentBoxStatus, entitlement, thumbnailUrl,"
						"lastUpdateTime, playableDate, contentSize, installDate, platform,"
						"uiCategory, skuId, disableLiveDetail, linkType, linkUri,"
						"serviceIdAddCont1, serviceIdAddCont2, serviceIdAddCont3,"
						"serviceIdAddCont4, serviceIdAddCont5, serviceIdAddCont6,"
						"serviceIdAddCont7, folderType, folderInfo, parentFolderId,"
						"positionInFolder, activeDate, entitlementTitleName,"
						"hddLocation, externalHddAppStatus, entitlementIdKamaji,"
						"mTime) VALUES ("
						"%Q, %Q, %Q, %Q, '2026-01-01 12:00:00.000', 0, 0, 0, 1, 100, 0, 1, 5, 1,"
						"%Q, 0, 0, 0, 0, NULL, NULL, NULL, %ld, '2026-01-01 12:00:00.000', 0,"
						"%Q, NULL, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,"
						"0, NULL, NULL, NULL, NULL, NULL, 0, 0, NULL, '2026-01-01 12:00:00.000')";

	for (const auto& tableName : tableNames) {
		for (const auto& item: folderContents) {
			std::map<std::string, std::string> values;

			if (readSFO("/system_data/priv/appmeta/" + item + "/param.sfo", values) != 0) {
				continue;
			}

			struct stat pathStat;
			if (stat(("/user/app/" + item + "/app.pkg").c_str(), &pathStat) < 0) {
				continue;
			}

			char* finalSQL = sqlite3_mprintf(
				sql, tableName.c_str(), 
				item.c_str(), values["CONTENT_ID"].c_str(), values["TITLE"].c_str(),
				("/user/appmeta/" + item).c_str(), values["CATEGORY"].c_str(),
				pathStat.st_size, ((values["CATEGORY"] == "gde") ? "app" : "game")
			);

			sqlite3_exec(db, finalSQL, NULL, NULL, NULL);
			sqlite3_free(finalSQL);
		}
	}

	int rc = writeDatabase("/system_data/priv/mms/app.db", db);
	if (rc != 0) {
		DEBUGLOG << "Failed to write db";
		show_message("Failed to write db");

		if (rc == -1) {
			show_message("App.db may be corrupted.");
		}
	}
	if (rc == 0) {
		notify_popup(NOTIF_ICON, "Database rebuilt!");
	}
}