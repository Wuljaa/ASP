#ifndef STOCK_DATABASE_H
#define STOCK_DATABASE_H

#include "StockRecord.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace std;

class StockDatabase {
    private:
        vector<StockRecord> records;
        
        unordered_set<string> uniqueTickers;

        unordered_map<string, vector<int>> byDate;
        unordered_map<string, vector<int>> byTicker;
        unordered_map<string, int> byTickerDate;

        unordered_map<string, double> closeSum;
        unordered_map<string, int> closeCount;
        unordered_map<string, long long> volumeSum;
        unordered_map<string, double> dividendSum;

        string makeKey(const string& ticker, const string& date) const;
        

    
    public:
        bool loadCSV(const string& filename, int limitRows = -1);

        int getRecordCount() const;
        bool tickerExists(const string& ticker) const;
        double getAverageClose(const string& ticker) const;
        long long getTotalVolume(const string& ticker) const;

        bool hasData(const string& ticker, const string& date) const;
        double getClosePrice(const string& ticker, const string& date) const;
        vector<StockRecord> getStocksByDate(const string& date) const;
        vector<string> getUniqueTickers() const;
        vector<pair<string, double>> getClosePricesForTicker(const string& ticker) const;
        pair<double, double> getOpenClose(const string& ticker, const string& date) const;
        double getDividends(const string& ticker, const string& date) const;

        double getHighestPriceInRange(const string& ticker, const string& fromDate, const string& toDate) const;
        int countDatesCloseAbove(double threshold) const;
        vector<StockRecord> getTop10VolumeByDate(const string& date) const;
        vector<StockRecord> getLowest5Close() const;
        vector<pair<string, double>> getTop5Dividends() const;
        bool insertRecord(StockRecord record);
        bool deleteRecord(const string& ticker, const string& date);

};

#endif