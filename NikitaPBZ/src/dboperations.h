#ifndef DBOPERATIONS_H
#define DBOPERATIONS_H

#pragma once
extern "C" {
#include "sqlite/sqlite3.h"
}
#include <string>
#include <vector>

struct DBData {
    std::string baggage;
    std::string flight;
    std::string passenger;
    int weight = 0;
    std::string reason;
};

class DBOperations
{
public:
    explicit DBOperations(const std::string &path = "../OOO_GIN.db");
    ~DBOperations();
    void OpenDB(const std::string &path);

    int AddToDB(const std::string &baggage, const std::string &flight, const std::string &passenger, int weight, const std::string &reason);

    DBData ReadFormDB(const std::string &baggage);

    int DelFromDB(const std::string &baggage);

    int UpdateInDB(const std::string &baggage, const std::string &newFlight, const std::string &newPassenger, int newWeight, const std::string &newReason);

    std::vector<DBData> ReadAllFromDB();

private:
    sqlite3 *db = nullptr;
};

#endif // DBOPERATIONS_H
