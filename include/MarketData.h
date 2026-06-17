#ifndef MARKET_DATA_H
#define MARKET_DATA_H

#include <string>

/**
 * Represents a single market data tick parsed from an input file.
 *
 * Timestamps are stored as std::string in "YYYY-MM-DD HH:MM:SS.mmm" format.
 * Lexicographic (string) comparison of this format is equivalent to chronological
 * ordering because the most-significant time components appear leftmost — making
 * std::string comparison correct and a separate numeric parse unnecessary.
 */
struct MarketData {
    std::string symbol;
    std::string timestamp;
    std::string price;
    std::string size;
    std::string exchange;
    std::string type;

    // Min-heap ordering: earlier timestamp wins; alphabetical symbol as tiebreaker
    bool operator>(const MarketData& other) const {
        if (timestamp == other.timestamp) {
            return symbol > other.symbol;
        }
        return timestamp > other.timestamp;
    }
};

#endif // MARKET_DATA_H
