#include "StockDatabase.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <unordered_set>

double safeStod(const std::string& value) {
    try {
        if (value.empty()) {
            return 0.0;
        }

        return std::stod(value);
    } catch (...) {
        std::cerr << "Ne mogu pretvoriti u broj: [" << value << "]" << std::endl;
        return 0.0;
    }
}

std::string StockDatabase::makeKey(const std::string& ticker, const std::string& date) const {
    return ticker + "|" + date;
}

bool StockDatabase::loadCSV(const std::string& filename, int limitRows) {
    std::ifstream file(filename);

    std::cout << "Pokusavam ucitati datoteku: " << filename << std::endl;

    if (!file.is_open()) {
        std::cerr << "Datoteka se ne moze otvoriti: " << filename << std::endl;
        return false;
    }

    std::string line;

    while (std::getline(file, line)) {
        if (!line.empty() && line != "\r") {
            break;
        }
    }

    if (line.empty() || line == "\r") {
        std::cout << "Nema headera." << std::endl;
        return false;
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    std::cout << "Header: " << line << std::endl;

    int loadedRows = 0;

    while (std::getline(file, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }

        if (limitRows != -1 && loadedRows >= limitRows) {
            break;
        }

        std::stringstream ss(line);

        std::string date;
        std::string ticker;
        std::string openStr;
        std::string highStr;
        std::string lowStr;
        std::string closeStr;
        std::string volumeStr;
        std::string dividendsStr;
        std::string stockSplitsStr;

        // CSV redoslijed:
        // Date,Ticker,Open,High,Low,Close,Volume,Dividends,Stock Splits
        std::getline(ss, date, ',');
        std::getline(ss, ticker, ',');
        std::getline(ss, openStr, ',');
        std::getline(ss, highStr, ',');
        std::getline(ss, lowStr, ',');
        std::getline(ss, closeStr, ',');
        std::getline(ss, volumeStr, ',');
        std::getline(ss, dividendsStr, ',');
        std::getline(ss, stockSplitsStr);

        if (date.empty() || ticker.empty()) {
            continue;
        }

        if (!stockSplitsStr.empty() && stockSplitsStr.back() == '\r') {
            stockSplitsStr.pop_back();
        }

        StockRecord record;

        record.id = static_cast<int>(records.size());
        record.date = date;
        record.ticker = ticker;

        record.open = safeStod(openStr);
        record.high = safeStod(highStr);
        record.low = safeStod(lowStr);
        record.close = safeStod(closeStr);

        record.volume = static_cast<long long>(safeStod(volumeStr));
        record.dividends = safeStod(dividendsStr);
        record.stock_splits = safeStod(stockSplitsStr);

        record.active = true;

        std::string key = makeKey(record.ticker, record.date);

        if (byTickerDate.find(key) != byTickerDate.end()) {
            continue;
        }

        records.push_back(record);

        int id = record.id;

        byDate[record.date].push_back(id);
        byTicker[record.ticker].push_back(id);
        byTickerDate[key] = id;
        uniqueTickers.insert(record.ticker);

        closeSum[record.ticker] += record.close;
        closeCount[record.ticker]++;
        volumeSum[record.ticker] += record.volume;
        dividendSum[record.ticker] += record.dividends;

        loadedRows++;
    }

    std::cout << "Ucitano redaka: " << loadedRows << std::endl;

    return true;
}

int StockDatabase::getRecordCount() const {
    return static_cast<int>(records.size());
}

bool StockDatabase::tickerExists(const std::string& ticker) const {
    return uniqueTickers.find(ticker) != uniqueTickers.end();
}

double StockDatabase::getAverageClose(const std::string& ticker) const {
    auto sumIt = closeSum.find(ticker);
    auto countIt = closeCount.find(ticker);

    if (sumIt == closeSum.end() || countIt == closeCount.end() || countIt->second == 0) {
        return -1;
    }

    return sumIt->second / countIt->second;
}

long long StockDatabase::getTotalVolume(const std::string& ticker) const {
    auto it = volumeSum.find(ticker);

    if (it == volumeSum.end()) {
        return -1;
    }

    return it->second;
}

bool StockDatabase::hasData(const std::string& ticker, const std::string& date) const {
    std::string key = makeKey(ticker, date);

    auto it = byTickerDate.find(key);

    if (it == byTickerDate.end()) {
        return false;
    }

    int recordId = it->second;

    return records[recordId].active;
}

double StockDatabase::getClosePrice(const std::string& ticker, const std::string& date) const {
    std::string key = makeKey(ticker, date);

    auto it = byTickerDate.find(key);

    if (it == byTickerDate.end()) {
        return -1;
    }

    int recordId = it->second;

    if (!records[recordId].active) {
        return -1;
    }

    return records[recordId].close;
}

std::vector<StockRecord> StockDatabase::getStocksByDate(const std::string& date) const {
    std::vector<StockRecord> result;

    auto it = byDate.find(date);

    if (it == byDate.end()) {
        return result;
    }

    for (int id : it->second) {
        if (records[id].active) {
            result.push_back(records[id]);
        }
    }

    return result;
}

std::vector<std::string> StockDatabase::getUniqueTickers() const {
    std::vector<std::string> result;

    for (const std::string& ticker : uniqueTickers) {
        result.push_back(ticker);
    }

    return result;
}

std::vector<std::pair<std::string, double>> StockDatabase::getClosePricesForTicker(const std::string& ticker) const {
    std::vector<std::pair<std::string, double>> result;

    auto it = byTicker.find(ticker);

    if (it == byTicker.end()) {
        return result;
    }

    for (int id : it->second) {
        if (records[id].active) {
            result.push_back({records[id].date, records[id].close});
        }
    }

    return result;
}

std::pair<double, double> StockDatabase::getOpenClose(const std::string& ticker, const std::string& date) const {
    std::string key = makeKey(ticker, date);

    auto it = byTickerDate.find(key);

    if (it == byTickerDate.end()) {
        return {-1, -1};
    }

    int recordId = it->second;

    if (!records[recordId].active) {
        return {-1, -1};
    }

    return {records[recordId].open, records[recordId].close};
}

double StockDatabase::getDividends(const std::string& ticker, const std::string& date) const {
    std::string key = makeKey(ticker, date);

    auto it = byTickerDate.find(key);

    if (it == byTickerDate.end()) {
        return -1;
    }

    int recordId = it->second;

    if (!records[recordId].active) {
        return -1;
    }

    return records[recordId].dividends;
}

double StockDatabase::getHighestPriceInRange(const std::string& ticker, const std::string& fromDate, const std::string& toDate) const {
    auto it = byTicker.find(ticker);

    if (it == byTicker.end()) {
        return -1;
    }

    double highest = -1;

    for (int id : it->second) {
        const StockRecord& record = records[id];

        if (record.active && record.date >= fromDate && record.date <= toDate) {
            if (record.high > highest) {
                highest = record.high;
            }
        }
    }

    return highest;
}

int StockDatabase::countDatesCloseAbove(double threshold) const {
    std::unordered_set<std::string> dates;

    for (const StockRecord& record : records) {
        if (record.active && record.close > threshold) {
            dates.insert(record.date);
        }
    }

    return static_cast<int>(dates.size());
}

std::vector<StockRecord> StockDatabase::getTop10VolumeByDate(const std::string& date) const {
    std::vector<StockRecord> result;

    auto it = byDate.find(date);

    if (it == byDate.end()) {
        return result;
    }

    for (int id : it->second) {
        if (records[id].active) {
            result.push_back(records[id]);
        }
    }

    std::sort(result.begin(), result.end(), [](const StockRecord& a, const StockRecord& b) {
        return a.volume > b.volume;
    });

    if (result.size() > 10) {
        result.resize(10);
    }

    return result;
}

std::vector<StockRecord> StockDatabase::getLowest5Close() const {
    std::vector<StockRecord> result;

    for (const StockRecord& record : records) {
        if (record.active) {
            result.push_back(record);
        }
    }

    std::sort(result.begin(), result.end(), [](const StockRecord& a, const StockRecord& b) {
        return a.close < b.close;
    });

    if (result.size() > 5) {
        result.resize(5);
    }

    return result;
}

std::vector<std::pair<std::string, double>> StockDatabase::getTop5Dividends() const {
    std::vector<std::pair<std::string, double>> result;

    for (const auto& item : dividendSum) {
        result.push_back({item.first, item.second});
    }

    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    if (result.size() > 5) {
        result.resize(5);
    }

    return result;
}

bool StockDatabase::insertRecord(StockRecord record) {
    if (record.date.empty() || record.ticker.empty()) {
        return false;
    }

    std::string key = makeKey(record.ticker, record.date);

    if (byTickerDate.find(key) != byTickerDate.end()) {
        return false;
    }

    record.id = static_cast<int>(records.size());
    record.active = true;

    records.push_back(record);

    int id = record.id;

    byDate[record.date].push_back(id);
    byTicker[record.ticker].push_back(id);
    byTickerDate[key] = id;
    uniqueTickers.insert(record.ticker);

    closeSum[record.ticker] += record.close;
    closeCount[record.ticker]++;
    volumeSum[record.ticker] += record.volume;
    dividendSum[record.ticker] += record.dividends;

    return true;
}

bool StockDatabase::deleteRecord(const std::string& ticker, const std::string& date) {
    std::string key = makeKey(ticker, date);

    auto it = byTickerDate.find(key);

    if (it == byTickerDate.end()) {
        return false;
    }

    int recordId = it->second;

    if (!records[recordId].active) {
        return false;
    }

    records[recordId].active = false;

    closeSum[ticker] -= records[recordId].close;
    closeCount[ticker]--;
    volumeSum[ticker] -= records[recordId].volume;
    dividendSum[ticker] -= records[recordId].dividends;

    byTickerDate.erase(key);

    return true;
}