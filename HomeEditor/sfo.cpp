#include <stdio.h>
#include <string>
#include <vector>
#include <map>

#define SFO_MAGIC   0x46535000u

struct SFOHeader {
    uint32_t magic;
    uint32_t version;
    uint32_t keysOffset;
    uint32_t valuesOffset;
    uint32_t entryCount;
};

struct SFOEntry {
    uint16_t keyOffset;
    uint16_t format;
    uint32_t length;
    uint32_t maxLength;
    uint32_t valOffset;
};

int readSFO(std::string path, std::map<std::string, std::string>& data) {
    FILE* file = fopen(path.c_str(), "rb");
    if (!file) {
        return 1;
    }

    SFOHeader header;
    if (fread(&header, sizeof(SFOHeader), 1, file) != 1) {
        fclose(file);
        return 1;
    }

    if (header.magic != SFO_MAGIC) {
        fclose(file);
        return 1;
    }

    std::vector<SFOEntry> entries(header.entryCount);
    if (fread(entries.data(), sizeof(SFOEntry), header.entryCount, file) != header.entryCount) {
        fclose(file);
        return 1;
    }

    fseek(file, 0, SEEK_END);
    size_t fileSize = ftell(file);

    size_t keyTableSize = header.valuesOffset - header.keysOffset;
    size_t valTableSize = fileSize - header.valuesOffset;

    std::vector<char> keyTable(keyTableSize);
    std::vector<char> valTable(valTableSize);

    fseek(file, header.keysOffset, SEEK_SET);
    fread(keyTable.data(), 1, keyTableSize, file);

    fseek(file, header.valuesOffset, SEEK_SET);
    fread(valTable.data(), 1, valTableSize, file);

    fclose(file);

    for (const auto& entry : entries) {
        std::string keyString = std::string(keyTable.data() + entry.keyOffset);
        if (entry.format == 0x0204) {
            data[keyString] = std::string(valTable.data() + entry.valOffset);
        }
        else {
            uint32_t intVal = *(uint32_t*)(valTable.data() + entry.valOffset);
            data[keyString] = std::to_string(intVal);
        }
    }

    return 0;
}