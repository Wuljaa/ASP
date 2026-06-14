#include "StockDatabase.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <string>

using namespace std;

template <typename Function>
auto measureTime(const std::string& operationName, Function function) {
    auto start = std::chrono::high_resolution_clock::now();

    auto result = function();

    auto end = std::chrono::high_resolution_clock::now();
    auto durationMs = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << "[Vrijeme] " << operationName << ": " << durationMs << " ms" << std::endl;

    return result;
}

void printRecord(const StockRecord& record) {
    std::cout
        << record.date << " | "
        << record.ticker << " | "
        << "open=" << record.open << " | "
        << "high=" << record.high << " | "
        << "low=" << record.low << " | "
        << "close=" << record.close << " | "
        << "volume=" << record.volume << " | "
        << "dividends=" << record.dividends << " | "
        << "splits=" << record.stock_splits
        << std::endl;
}

int main() {
    std::cout << "Program je pokrenut." << std::endl;

    StockDatabase db;

    bool loaded = measureTime("Ucitavanje CSV datoteke", [&]() {
        return db.loadCSV("test.csv", 100000); /*kasnije skinut stocks.csv i testirati s njim*/
    });

    if (!loaded) {
        std::cout << "CSV nije ucitan." << std::endl;
        return 1;
    }

    std::cout << "Broj zapisa: " << db.getRecordCount() << std::endl;

    std::string testTicker = "ED";
    std::string testDate = "1962-01-02";
    std::string fromDate = "1962-01-01";
    std::string toDate = "1962-12-31";

    std::cout << "\n--- TESTOVI UPITA ---\n" << std::endl;

    // 1. Dohvati sve podatke za određeni datum.
    auto stocksByDate = measureTime("1. Svi podaci za datum", [&]() {
        return db.getStocksByDate(testDate);
    });

    std::cout << "Broj zapisa za datum " << testDate << ": " << stocksByDate.size() << std::endl;

    for (size_t i = 0; i < stocksByDate.size() && i < 5; i++) {
        printRecord(stocksByDate[i]);
    }

    // 2. Prosjecna close cijena.
    double averageClose = measureTime("2. Prosjecna close cijena", [&]() {
        return db.getAverageClose(testTicker);
    });

    std::cout << "Prosjecna close cijena za " << testTicker << ": " << averageClose << std::endl;

    // 3. Najvisa cijena u razdoblju.
    double highestPrice = measureTime("3. Najvisa cijena u razdoblju", [&]() {
        return db.getHighestPriceInRange(testTicker, fromDate, toDate);
    });

    std::cout << "Najvisa cijena za " << testTicker << " od "
              << fromDate << " do " << toDate << ": "
              << highestPrice << std::endl;

    // 4. Jedinstveni tickeri.
    auto uniqueTickers = measureTime("4. Jedinstveni tickeri", [&]() {
        return db.getUniqueTickers();
    });

    std::cout << "Broj jedinstvenih tickera: " << uniqueTickers.size() << std::endl;
    std::cout << "Prvih nekoliko tickera: ";

    for (size_t i = 0; i < uniqueTickers.size() && i < 10; i++) {
        std::cout << uniqueTickers[i] << " ";
    }

    std::cout << std::endl;

    // 5. Provjera postoji li ticker.
    bool exists = measureTime("5. Provjera postoji li ticker", [&]() {
        return db.tickerExists(testTicker);
    });

    std::cout << "Postoji li " << testTicker << "? "
              << (exists ? "DA" : "NE") << std::endl;

    // 6. Broj datuma kada je barem jedna dionica imala close iznad praga.
    int countAbove = measureTime("6. Broj datuma s close iznad praga", [&]() {
        return db.countDatesCloseAbove(0.25);
    });

    std::cout << "Broj datuma gdje je barem jedna dionica imala close > 0.25: "
              << countAbove << std::endl;

    // 7. Close cijena za ticker i datum.
    double closePrice = measureTime("7. Close cijena za ticker i datum", [&]() {
        return db.getClosePrice(testTicker, testDate);
    });

    std::cout << "Close cijena za " << testTicker << " na "
              << testDate << ": " << closePrice << std::endl;

    // 8. Svi datumi i close cijene za ticker.
    auto closeHistory = measureTime("8. Svi datumi i close cijene za ticker", [&]() {
        return db.getClosePricesForTicker(testTicker);
    });

    std::cout << "Broj close zapisa za " << testTicker << ": "
              << closeHistory.size() << std::endl;

    for (size_t i = 0; i < closeHistory.size() && i < 5; i++) {
        std::cout << closeHistory[i].first << " -> "
                  << closeHistory[i].second << std::endl;
    }

    // 9. Ukupni volumen.
    long long totalVolume = measureTime("9. Ukupni volumen", [&]() {
        return db.getTotalVolume(testTicker);
    });

    std::cout << "Ukupni volumen za " << testTicker << ": "
              << totalVolume << std::endl;

    // 10. Ima li podataka za datum i ticker.
    bool hasData = measureTime("10. Ima li podataka za ticker i datum", [&]() {
        return db.hasData(testTicker, testDate);
    });

    std::cout << "Ima li podataka za " << testTicker << " na "
              << testDate << "? " << (hasData ? "DA" : "NE") << std::endl;

    // 11. Open i close za ticker i datum.
    auto openClose = measureTime("11. Open i close za ticker i datum", [&]() {
        return db.getOpenClose(testTicker, testDate);
    });

    std::cout << "Open=" << openClose.first
              << ", Close=" << openClose.second << std::endl;

    // 12. Dividenda za ticker i datum.
    double dividends = measureTime("12. Dividenda za ticker i datum", [&]() {
        return db.getDividends(testTicker, testDate);
    });

    std::cout << "Dividenda za " << testTicker << " na "
              << testDate << ": " << dividends << std::endl;

    // 13. Top 10 po volumenu za datum.
    auto topVolume = measureTime("13. Top 10 po volumenu za datum", [&]() {
        return db.getTop10VolumeByDate(testDate);
    });

    std::cout << "Top 10 dionica po volumenu za " << testDate << ":" << std::endl;

    for (const StockRecord& record : topVolume) {
        printRecord(record);
    }

    // 14. Top 5 najnizih close cijena.
    auto lowestClose = measureTime("14. Top 5 najnizih close cijena", [&]() {
        return db.getLowest5Close();
    });

    std::cout << "Top 5 najnizih close cijena:" << std::endl;

    for (const StockRecord& record : lowestClose) {
        printRecord(record);
    }

    // 15. Top 5 dividendi.
    auto topDividends = measureTime("15. Top 5 dividendi", [&]() {
        return db.getTop5Dividends();
    });

    std::cout << "Top 5 tickera po ukupnim dividendama:" << std::endl;

    for (const auto& item : topDividends) {
        std::cout << item.first << " -> " << item.second << std::endl;
    }

    // 16. Unos i brisanje.
    std::cout << "\n--- TEST UNOSA I BRISANJA ---\n" << std::endl;

    StockRecord newRecord;
    newRecord.date = "2099-01-01";
    newRecord.ticker = "TEST";
    newRecord.open = 10;
    newRecord.high = 15;
    newRecord.low = 8;
    newRecord.close = 12;
    newRecord.volume = 100000;
    newRecord.dividends = 1;
    newRecord.stock_splits = 0;
    newRecord.active = true;

    bool inserted = measureTime("16. Unos novog zapisa", [&]() {
        return db.insertRecord(newRecord);
    });

    std::cout << "Unos TEST zapisa: "
              << (inserted ? "USPJESAN" : "NEUSPJESAN") << std::endl;

    std::cout << "Postoji TEST nakon unosa? "
              << (db.hasData("TEST", "2099-01-01") ? "DA" : "NE")
              << std::endl;

    bool deleted = measureTime("16. Brisanje zapisa", [&]() {
        return db.deleteRecord("TEST", "2099-01-01");
    });

    std::cout << "Brisanje TEST zapisa: "
              << (deleted ? "USPJESNO" : "NEUSPJESNO") << std::endl;

    std::cout << "Postoji TEST nakon brisanja? "
              << (db.hasData("TEST", "2099-01-01") ? "DA" : "NE")
              << std::endl;

    return 0;
}