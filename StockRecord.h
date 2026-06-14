#ifndef STOCK_RECORD_H
#define STOCK_RECORD_H

#include <string>

struct StockRecord {
    int id;
    std::string date;
    std::string ticker;

    double open;
    double high;
    double low;
    double close;

    long long volume;
    double dividends;
    double stock_splits;

    bool active;

    bool operator<(const StockRecord& other) const {
        return volume < other.volume;
    }
};

#endif