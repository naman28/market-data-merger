#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <chrono>
#include "MarketDataReader.h"

namespace fs = std::filesystem;

/**
 * Market Data Merger — entry point.
 *
 * Usage: ./bin/market_data_merger <chunkSize> <k> <outputFile> <inputFolder>
 *
 *   chunkSize   : Number of records read per file per chunk (controls RAM usage).
 *                 Larger values use more memory but reduce I/O overhead.
 *   k           : Max concurrent file-reader threads (keep ≤ 100 to respect OS
 *                 file-descriptor limits; optimal is typically 50–100).
 *   outputFile  : Path for the merged, chronologically sorted output file.
 *   inputFolder : Directory containing per-symbol input files (SYM_*.txt).
 *
 * Example:
 *   ./bin/market_data_merger 1000 99 output.txt ./trading_data_files
 */
int main(int argc, char* argv[]) {
    // 4 positional args required → argc must be 5 (program name + 4 args)
    if (argc < 5) {
        std::cerr << "Usage: " << argv[0]
                  << " <chunkSize> <k> <outputFile> <inputFolder>" << std::endl;
        return 1;
    }

    int chunkSize        = std::stoi(argv[1]);  // records per chunk per file
    size_t k             = std::stoi(argv[2]);  // max concurrent threads
    std::string outputFile  = argv[3];
    std::string inputFolder = argv[4];

    std::vector<std::string> fileNames;
    for (const auto& entry : fs::directory_iterator(inputFolder)) {
        if (entry.is_regular_file()) {
            fileNames.push_back(entry.path().string());
        }
    }

    auto start = std::chrono::high_resolution_clock::now();

    MarketDataReader reader;
    reader.readFilesInBatches(fileNames, k, outputFile, chunkSize);

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Total running time: " << elapsed.count() << " seconds." << std::endl;

    return 0;
}
