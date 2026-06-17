#include <vector>
#include <string>
#include <filesystem>
#include "FileManager.h"

namespace fs = std::filesystem;

/**
 * FileManager — Singleton that tracks per-symbol file read state.
 *
 * The singleton pattern is used here to give MarketDataReader a single,
 * shared source of truth for each file's current read position and EOF status.
 * All entries are inserted once (via initializeFileData) before any threads
 * are spawned, so no concurrent insertions ever occur — preserving reference
 * validity for the lifetime of the merge operation.
 */
FileManager& FileManager::getInstance() {
    static FileManager instance;
    return instance;
}

/**
 * Pre-populate the file state map for all input symbols.
 * Must be called before any threads access getFileData().
 */
void FileManager::initializeFileData(const std::vector<std::string>& fileNames) {
    for (const auto& fileName : fileNames) {
        std::string symbol = fs::path(fileName).stem().string();
        fileDataMap[symbol] = {fileName};
    }
}

/**
 * Returns a reference to the mutable FileData for the given symbol.
 * Safe to call from multiple threads concurrently only after initializeFileData
 * has completed (no map insertions occur after that point).
 */
FileData& FileManager::getFileData(const std::string& symbol) {
    return fileDataMap[symbol];
}
