#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <fstream>
#include <unordered_map>
#include <string>

struct FileData {
    std::string fileName;
    std::streampos position = 0;
    bool eofReached = false;
    bool firstRead = true;
    int elementsWritten = 0;
};

class FileManager {
public:
    static FileManager& getInstance();
    void initializeFileData(const std::vector<std::string>& fileNames);
    FileData& getFileData(const std::string& symbol);

private:
    FileManager() = default;
    std::unordered_map<std::string, FileData> fileDataMap;
};

#endif // FILE_MANAGER_H
