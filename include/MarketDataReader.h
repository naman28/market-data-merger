#ifndef MARKET_DATA_READER_H
#define MARKET_DATA_READER_H

#include <queue>
#include <mutex>
#include "MarketData.h"
#include "FileManager.h"

class MarketDataReader {
public:
    void readFilesInBatches(const std::vector<std::string>& fileNames, size_t k, const std::string& outputFile, int chunkSize);

private:
    void readChunk(FileData& fileData, std::priority_queue<MarketData, std::vector<MarketData>, std::greater<MarketData>>& minHeap, std::mutex& heapMutex, int chunkSize);
};

#endif // MARKET_DATA_READER_H
