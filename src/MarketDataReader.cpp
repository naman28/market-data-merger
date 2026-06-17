#include "MarketDataReader.h"
#include "FileManager.h"
#include <fstream>
#include <sstream>
#include <thread>
#include <iostream>
#include <chrono>
#include <unordered_set>
#include <filesystem>
#include <algorithm> // for std::min

// Use the standard filesystem namespace (std::__fs is a non-standard Apple Clang internal)
namespace fs = std::filesystem;

/**
 * Reads up to `chunkSize` lines from a single symbol file into the shared min-heap.
 *
 * Thread-safety note: `fileData` is captured by reference, but the underlying
 * unordered_map in FileManager is fully pre-populated before any threads are
 * spawned (see initializeFileData). Because no insertions occur after that point,
 * the map never reallocates and these references remain valid throughout execution.
 * The min-heap is protected by `heapMutex`.
 */
void MarketDataReader::readChunk(FileData& fileData, std::priority_queue<MarketData, std::vector<MarketData>, std::greater<MarketData>>& minHeap, std::mutex& heapMutex, int chunkSize) {
    std::ifstream file(fileData.fileName, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open the file: " << fileData.fileName << std::endl;
        return;
    }

    // Resume reading from where we left off in the previous chunk
    file.seekg(fileData.position);
    std::string line;

    // Skip the header row on first read
    if (fileData.firstRead && std::getline(file, line)) {
        fileData.firstRead = false;
    }

    int linesReadInThisChunk = 0;
    while (linesReadInThisChunk < chunkSize && std::getline(file, line)) {
        std::stringstream ss(line);
        MarketData data;
        std::getline(ss, data.timestamp, ',');
        std::getline(ss, data.price, ',');
        std::getline(ss, data.size, ',');
        std::getline(ss, data.exchange, ',');
        std::getline(ss, data.type, ',');
        data.symbol = fs::path(fileData.fileName).stem().string();

        {
            std::lock_guard<std::mutex> lock(heapMutex);
            minHeap.push(data);
        }
        linesReadInThisChunk++;
    }

    // Persist file position for next chunk read
    fileData.position = file.tellg();
    fileData.eofReached = file.eof();
    file.close();
}

/**
 * Merges all input files into a single sorted output file using a k-way merge
 * with a min-heap (priority queue).
 *
 * Algorithm complexity: O(N log k) time, O(k * chunkSize) space
 *   where N = total records across all files, k = max concurrent files.
 *
 * At any point, at most k*chunkSize records reside in RAM — keeping memory
 * usage bounded regardless of total input size (100GB+).
 */
void MarketDataReader::readFilesInBatches(const std::vector<std::string>& fileNames, size_t k, const std::string& outputFile, int chunkSize) {
    FileManager& fileManager = FileManager::getInstance();
    fileManager.initializeFileData(fileNames);

    std::priority_queue<MarketData, std::vector<MarketData>, std::greater<MarketData>> minHeap;
    std::mutex heapMutex;
    std::unordered_set<std::string> symbolsWithElementsWritten;
    std::ofstream outFile(outputFile);
    outFile << "Symbol, Timestamp, Price, Size, Exchange, Type" << std::endl;

    // Phase 1: Load the first chunk from each file in batches of k concurrent threads
    for (size_t batchStart = 0; batchStart < fileNames.size(); batchStart += k) {
        size_t batchEnd = std::min(batchStart + k, fileNames.size());
        std::vector<std::thread> initialThreads;

        for (size_t i = batchStart; i < batchEnd; ++i) {
            std::string symbol = fs::path(fileNames[i]).stem().string();
            auto& fileData = fileManager.getFileData(symbol);
            if (!fileData.eofReached) {
                initialThreads.emplace_back([&fileData, &minHeap, &heapMutex, chunkSize, this]() {
                    readChunk(fileData, minHeap, heapMutex, chunkSize);
                });
            }
        }

        for (auto& thread : initialThreads) {
            thread.join();
        }
    }

    // Phase 2: Drain the heap, writing sorted records to output.
    // After each drain batch, refill from the files that contributed records.
    while (!minHeap.empty()) {
        int elementsWritten = 0;
        while (!minHeap.empty() && elementsWritten < chunkSize) {
            auto data = minHeap.top();
            minHeap.pop();
            outFile << data.symbol << ", " << data.timestamp << ", " << data.price
                    << ", " << data.size << ", " << data.exchange << ", " << data.type << "\n";
            elementsWritten++;
            fileManager.getFileData(data.symbol).elementsWritten++;
            symbolsWithElementsWritten.insert(data.symbol);
        }

        // Refill the heap from any symbol whose records were just drained
        for (size_t batchStart = 0; batchStart < symbolsWithElementsWritten.size(); batchStart += k) {
            std::vector<std::thread> threads;

            auto symbolIter = symbolsWithElementsWritten.begin();
            std::advance(symbolIter, batchStart);

            size_t symbolsProcessedInBatch = 0;
            for (auto it = symbolIter; it != symbolsWithElementsWritten.end() && symbolsProcessedInBatch < k; ++it) {
                const std::string& symbol = *it;
                auto& fileData = fileManager.getFileData(symbol);

                int tempChunkSize = fileData.elementsWritten;
                if (fileData.elementsWritten > 0 && !fileData.eofReached) {
                    threads.emplace_back([&fileData, &minHeap, &heapMutex, tempChunkSize, this]() {
                        readChunk(fileData, minHeap, heapMutex, tempChunkSize);
                    });
                    fileData.elementsWritten = 0;
                    symbolsProcessedInBatch++;
                }
            }

            for (auto& thread : threads) {
                thread.join();
            }
        }
        symbolsWithElementsWritten.clear();
    }

    outFile.flush();
    outFile.close();
}
