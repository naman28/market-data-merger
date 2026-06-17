#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <filesystem>
#include <cassert>
#include "../include/FileManager.h"
#include "../include/MarketDataReader.h"
#include "../include/MarketData.h"

namespace fs = std::filesystem;

struct DataRecord {
    std::string symbol;
    std::string timestamp;
    std::string price;
    std::string size;
    std::string exchange;
    std::string type;
};

bool checkOrder(std::string filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return false;
    }

    std::string line;
    std::getline(file, line); // Skip the header line

    std::vector<DataRecord> sorted_data;
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string token;
        DataRecord record;

        std::getline(ss, record.symbol, ',');
        std::getline(ss, record.timestamp, ',');
        std::getline(ss, record.price, ',');
        std::getline(ss, record.size, ',');
        std::getline(ss, record.exchange, ',');
        std::getline(ss, record.type, ',');

        // Trim leading and trailing spaces from the extracted fields
        record.symbol = record.symbol.substr(record.symbol.find_first_not_of(" "), record.symbol.find_last_not_of(" ") - record.symbol.find_first_not_of(" ") + 1);
        record.timestamp = record.timestamp.substr(record.timestamp.find_first_not_of(" "), record.timestamp.find_last_not_of(" ") - record.timestamp.find_first_not_of(" ") + 1);
        record.price = record.price.substr(record.price.find_first_not_of(" "), record.price.find_last_not_of(" ") - record.price.find_first_not_of(" ") + 1);
        record.size = record.size.substr(record.size.find_first_not_of(" "), record.size.find_last_not_of(" ") - record.size.find_first_not_of(" ") + 1);
        record.exchange = record.exchange.substr(record.exchange.find_first_not_of(" "), record.exchange.find_last_not_of(" ") - record.exchange.find_first_not_of(" ") + 1);
        record.type = record.type.substr(record.type.find_first_not_of(" "), record.type.find_last_not_of(" ") - record.type.find_first_not_of(" ") + 1);

        sorted_data.push_back(record);
    }

    for (size_t i = 0; i < sorted_data.size() - 1; ++i) {
        if (sorted_data[i].timestamp > sorted_data[i + 1].timestamp || 
            (sorted_data[i].timestamp == sorted_data[i + 1].timestamp && sorted_data[i].symbol > sorted_data[i + 1].symbol)) {
            return false;
        }
    }
    return true;
}

void runTests() {
    // Setup test data
    
    std::vector<std::string> fileNames;

    for (const auto& entry : fs::directory_iterator("./trading_data_files")) {
        if (entry.is_regular_file()) {
            fileNames.push_back(entry.path().string());
        }
    }

    MarketDataReader reader;
    int chunkSize = 100;
    int k = 99;
    reader.readFilesInBatches(fileNames, k, "output.txt", chunkSize);

    std::ifstream outputFile("output.txt");
    std::string line;
    std::vector<std::string> lines;
    while (std::getline(outputFile, line)) {
        lines.push_back(line);
    }
    assert(lines.size() == 100001); // Including header
    assert(checkOrder("output.txt") == true); // Check if the output file is sorted
    std::cout << "All tests passed!" << std::endl;
}

int main() {
    runTests();
    return 0;
}
