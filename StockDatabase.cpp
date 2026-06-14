#include "StockDatabase.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <unordered_set>

using namespace std;

double safeStod(const string& value) {
    try {
        if (value.empty()) {
            return 0.0;
        }

        return stod(value);
    } catch (...) {
        cerr << "Ne mogu pretvoriti u broj: [" << value << "]" << endl;
        return 0.0;
    }
}

string StockDatabase::makeKey(const string& ticker, const string& date) const {
    return ticker + "|" + date;
}

bool StockDatabase::loadCSV(const string& filename, int limitRows) {
    ifstream file(filename); // otvorimo input file stream

    cout << "Pokusavam ucitati datoteku: " << filename << endl;

    if (!file.is_open()) {
        cerr << "Datoteka se ne moze otvoriti: " << filename << endl;
        return false;
    }

    string line;

    // iz file ucitamo iducu liniju u varijabu line i preskacemo prazne linije na pocetku
    while (getline(file, line)) {
        if (!line.empty() && line != "\r") {
            break;
        }
    }

    // provjerimo imamo li header
    if (line.empty() || line == "\r") {
        cout << "Nema headera." << endl;
        return false;
    }

    // makni novi red s kraja linije ako postoji
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    cout << "Header: " << line << endl;

    int loadedRows = 0;

    while (getline(file, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }

        if (limitRows != -1 && loadedRows >= limitRows) {
            break;
        }

        // ucitamo string stream iz linije
        stringstream ss(line);

        string date;
        string ticker;
        string openStr;
        string highStr;
        string lowStr;
        string closeStr;
        string volumeStr;
        string dividendsStr;
        string stockSplitsStr;

        // CSV redoslijed:
        // Date,Ticker,Open,High,Low,Close,Volume,Dividends,Stock Splits
        getline(ss, date, ',');
        getline(ss, ticker, ',');
        getline(ss, openStr, ',');
        getline(ss, highStr, ',');
        getline(ss, lowStr, ',');
        getline(ss, closeStr, ',');
        getline(ss, volumeStr, ',');
        getline(ss, dividendsStr, ',');
        getline(ss, stockSplitsStr);

        if (date.empty() || ticker.empty()) {
            continue;
        }

        // ako je \r na kraju stockSplitsStr, makni ga
        if (!stockSplitsStr.empty() && stockSplitsStr.back() == '\r') {
            stockSplitsStr.pop_back();
        }

        StockRecord record;

        record.date = date;
        record.ticker = ticker;

        record.open = safeStod(openStr);
        record.high = safeStod(highStr);
        record.low = safeStod(lowStr);
        record.close = safeStod(closeStr);

        record.volume = safeStod(volumeStr);
        record.dividends = safeStod(dividendsStr);
        record.stock_splits = safeStod(stockSplitsStr);

        insertRecord(record);

        loadedRows++;
    }

    cout << "Ucitano redaka: " << loadedRows << endl;

    return true;
}

int StockDatabase::getRecordCount() const {
    return static_cast<int>(records.size());
}

bool StockDatabase::tickerExists(const std::string& ticker) const {
    auto it = uniqueTickers.find(ticker);
    return it != uniqueTickers.end();
}

double StockDatabase::getAverageClose(const string& ticker) const {
    auto sumIt = closeSum.find(ticker);
    auto countIt = closeCount.find(ticker);

    if (sumIt == closeSum.end() || countIt == closeCount.end() || countIt->second == 0) {
        return -1;
    }

    return sumIt->second / countIt->second;
}

long long StockDatabase::getTotalVolume(const string& ticker) const {
    auto it = volumeSum.find(ticker);

    if (it == volumeSum.end()) {
        return -1;
    }

    return it->second;
}

bool StockDatabase::hasData(const string& ticker, const string& date) const {
    string key = makeKey(ticker, date);

    auto it = byTickerDate.find(key);

    if (it == byTickerDate.end()) {
        return false;
    }

    int recordId = it->second;

    return records[recordId].active;
}

double StockDatabase::getClosePrice(const string& ticker, const string& date) const {
    string key = makeKey(ticker, date);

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

vector<StockRecord> StockDatabase::getStocksByDate(const string& date) const {
    vector<StockRecord> result;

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

vector<string> StockDatabase::getUniqueTickers() const {
    vector<string> result;

    for (const string& ticker : uniqueTickers) {
        result.push_back(ticker);
    }

    return result;
}

vector<pair<string, double>> StockDatabase::getClosePricesForTicker(const string& ticker) const {
    vector<pair<string, double>> result;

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

pair<double, double> StockDatabase::getOpenClose(const string& ticker, const string& date) const {
    string key = makeKey(ticker, date);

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

double StockDatabase::getDividends(const string& ticker, const string& date) const {
    string key = makeKey(ticker, date);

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

double StockDatabase::getHighestPriceInRange(const string& ticker, const string& fromDate, const string& toDate) const {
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
    unordered_set<string> dates;

    for (const StockRecord& record : records) {
        if (record.active && record.close > threshold) {
            dates.insert(record.date);
        }
    }

    return dates.size();
}

vector<StockRecord> StockDatabase::getTop10VolumeByDate(const string& date) const {
    vector<StockRecord> result = getStocksByDate(date);

    // Sortiraj po volumenu silazno
    sort(result.begin(), result.end(), [](const StockRecord& a, const StockRecord& b) {
        return a.volume > b.volume;
    });

    // Uzmi prvih 10
    if (result.size() > 10) {
        result.resize(10);
    }

    return result;
}

vector<StockRecord> StockDatabase::getLowest5Close() const {
    vector<StockRecord> result;

    for (const StockRecord& record : records) {
        if (record.active) {
            result.push_back(record);
        }
    }

    sort(result.begin(), result.end(), [](const StockRecord& a, const StockRecord& b) {
        return a.close < b.close;
    });

    if (result.size() > 5) {
        result.resize(5);
    }

    return result;
}

vector<pair<string, double>> StockDatabase::getTop5Dividends() const {
    vector<pair<string, double>> result;

    for (const auto& item : dividendSum) {
        result.push_back({item.first, item.second});
    }

    sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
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

    string key = makeKey(record.ticker, record.date);

    // Ako nije kraj, znaci da postoji znaci da nemoze staviti nutra kad vec postoji
    if (byTickerDate.find(key) != byTickerDate.end()) {
        return false;
    }

    record.id = records.size();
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

bool StockDatabase::deleteRecord(const string& ticker, const string& date) {
    string key = makeKey(ticker, date);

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