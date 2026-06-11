#ifndef STOCK_DATABASE_H
#define STOCK_DATABASE_H

#include "StockRecord.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

class StockDatabase {
    private:
        std::vector<StockRecord> records;
        std::unordered_map<std::string, std::vector<int>> byDate;
        std::unordered_map<std::string, std::vector<int>> byTicker;
        std::unordered_set<std::string> uniqueTickers;

        std::unordered_map<std::string,int> byTickerDate;

        std::unordered_map<std::string, double> closeSum;
        std::unordered_map<std::string, int> closeCount;
        std::unordered_map<std::string, long long> volumeSum;
        std::unordered_map<std::string, double> dividendSum;

        std::string makeKey(const std::string& ticker, const std::string& date) const;
        

    
    public:
        bool loadCSV(const std::string& filename, int limitRows = -1);

        int getRecordCount() const;
        bool tickerExists(const std::string& ticker) const;
        double getAverageClose(const std::string& ticker) const;
        long long getTotalVolume(const std::string& ticker) const;

        bool hasData(const std::string& ticker, const std::string& date) const;
        double getClosePrice(const std::string& ticker, const std::string& date) const;
        std::vector<StockRecord> getStocksByDate(const std::string& date) const;
        std::vector<std::string> getUniqueTickers() const;
        std::vector<std::pair<std::string, double>> getClosePricesForTicker(const std::string& ticker) const;
        std::pair<double, double> getOpenClose(const std::string& ticker, const std::string& date) const;
        double getDividends(const std::string& ticker, const std::string& date) const;

        double getHighestPriceInRange(const std::string& ticker, const std::string& fromDate, const std::string& toDate) const;
        int countDatesCloseAbove(double threshold) const;
        std::vector<StockRecord> getTop10VolumeByDate(const std::string& date) const;
        std::vector<StockRecord> getLowest5Close() const;
        std::vector<std::pair<std::string, double>> getTop5Dividends() const;
        bool insertRecord(StockRecord record);
        bool deleteRecord(const std::string& ticker, const std::string& date);

};

#endif