#include "dboperations.h"
#include "schema.h"

#include <initializer_list>

namespace {

// Подготовленный запрос: освобождается сам при выходе из области видимости
class Query {
public:
    Query(sqlite3 *db, const char *sql, std::initializer_list<std::string> args = {}) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            throw std::string(sqlite3_errmsg(db));
        }
        int index = 1;
        for (const std::string &arg : args) {
            sqlite3_bind_text(stmt, index++, arg.c_str(), -1, SQLITE_TRANSIENT);
        }
    }
    ~Query() { sqlite3_finalize(stmt); }
    Query(const Query &) = delete;
    Query &operator=(const Query &) = delete;

    // true - получена строка, false - запрос выполнен до конца
    bool next() {
        const int code = sqlite3_step(stmt);
        if (code == SQLITE_ROW) return true;
        if (code == SQLITE_DONE) return false;
        throw std::string(sqlite3_errmsg(sqlite3_db_handle(stmt)));
    }

    std::string text(int column) const {
        const unsigned char *value = sqlite3_column_text(stmt, column);
        return value ? reinterpret_cast<const char *>(value) : "";
    }

    int number(int column) const { return sqlite3_column_int(stmt, column); }

private:
    sqlite3_stmt *stmt = nullptr;
};

void run(sqlite3 *db, const char *sql, std::initializer_list<std::string> args = {}) {
    Query query(db, sql, args);
    query.next();
}

// Транзакция откатывается, если не был вызван commit()
class Transaction {
public:
    explicit Transaction(sqlite3 *db) : db(db) { run(db, "BEGIN IMMEDIATE"); }
    ~Transaction() {
        if (!done) sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
    }
    void commit() {
        run(db, "COMMIT");
        done = true;
    }

private:
    sqlite3 *db;
    bool done = false;
};

// Добавляет пассажира и рейс в справочники, если их там ещё нет
void ensureReferences(sqlite3 *db, const std::string &flight, const std::string &passenger) {
    run(db, "INSERT OR IGNORE INTO Flight(label) VALUES(?1)", {flight});
    run(db, "INSERT INTO Passenger(label) SELECT ?1 "
            "WHERE NOT EXISTS(SELECT 1 FROM Passenger WHERE label = ?1)", {passenger});
}

// Убирает пассажиров, на которых не ссылается ни один документ
void dropOrphanPassengers(sqlite3 *db) {
    run(db, "DELETE FROM Passenger WHERE id NOT IN (SELECT person_id FROM Dispatch)");
}

DBData toData(const Query &row) {
    DBData data;
    data.baggage = row.text(0);
    data.flight = row.text(1);
    data.passenger = row.text(2);
    data.weight = row.number(3);
    data.reason = row.text(4);
    return data;
}

} // namespace

DBOperations::DBOperations(const std::string &path)
{
    OpenDB(path);
    char *error = nullptr;
    if (sqlite3_exec(db, kSchema, nullptr, nullptr, &error) != SQLITE_OK) {
        const std::string message = error ? error : "Unknown error";
        sqlite3_free(error);
        sqlite3_close(db);
        throw message;
    }
}

DBOperations::~DBOperations()
{
    sqlite3_close(db);
}

void DBOperations::OpenDB(const std::string &path)
{
    if (sqlite3_open(path.c_str(), &db) != SQLITE_OK) {
        throw std::string("Can't open db");
    }
}

int DBOperations::AddToDB(const std::string &baggage, const std::string &flight,
                          const std::string &passenger, int weight, const std::string &reason)
{
    try {
        Transaction transaction(db);
        ensureReferences(db, flight, passenger);
        run(db, "INSERT INTO Agent(label) SELECT 'Не назначен' "
                "WHERE NOT EXISTS(SELECT 1 FROM Agent WHERE label = 'Не назначен')");
        // повторная бирка или неверный формат отклоняются ограничениями Bag
        run(db, "INSERT INTO Bag(code, reason, group_id) "
                "SELECT ?1, ?2, id FROM Flight WHERE label = ?3", {baggage, reason, flight});
        run(db, "INSERT INTO Dispatch(person_id, agent_id, opened) "
                "SELECT p.id, a.id, date('now') FROM Passenger p, Agent a "
                "WHERE p.label = ?1 AND a.label = 'Не назначен' LIMIT 1", {passenger});
        const std::string document = std::to_string(sqlite3_last_insert_rowid(db));
        run(db, "INSERT INTO DispatchLine(doc_id, item_id, kg) "
                "SELECT ?1, id, CAST(?2 AS INTEGER) FROM Bag WHERE code = ?3",
            {document, std::to_string(weight), baggage});
        transaction.commit();
        return 0;
    } catch (const std::string &) {
        return -1;
    }
}

int DBOperations::UpdateInDB(const std::string &baggage, const std::string &newFlight,
                             const std::string &newPassenger, int newWeight, const std::string &newReason)
{
    try {
        Transaction transaction(db);

        std::string document;
        {
            Query find(db, "SELECT id FROM Cards WHERE code = ?1", {baggage});
            if (!find.next()) return -1;
            document = find.text(0);
        }

        ensureReferences(db, newFlight, newPassenger);
        run(db, "UPDATE Bag SET reason = ?1, "
                "group_id = (SELECT id FROM Flight WHERE label = ?2) WHERE code = ?3",
            {newReason, newFlight, baggage});
        run(db, "UPDATE Dispatch SET person_id = "
                "(SELECT id FROM Passenger WHERE label = ?1 LIMIT 1) WHERE id = ?2",
            {newPassenger, document});
        run(db, "UPDATE DispatchLine SET kg = CAST(?1 AS INTEGER) WHERE doc_id = ?2 "
                "AND item_id = (SELECT id FROM Bag WHERE code = ?3)",
            {std::to_string(newWeight), document, baggage});
        dropOrphanPassengers(db);
        transaction.commit();
        return 0;
    } catch (const std::string &) {
        return -1;
    }
}

DBData DBOperations::ReadFormDB(const std::string &baggage)
{
    Query query(db, "SELECT code, flight, person, kg, reason FROM Cards WHERE code = ?1", {baggage});
    return query.next() ? toData(query) : DBData{};
}

// Удаляет ошибочную открытую запись; закрытые документы не затрагиваются
int DBOperations::DelFromDB(const std::string &baggage)
{
    Transaction transaction(db);

    std::string document;
    {
        Query find(db, "SELECT id FROM Cards WHERE code = ?1", {baggage});
        if (!find.next()) return -1;
        document = find.text(0);
    }

    run(db, "DELETE FROM DispatchLine WHERE doc_id = ?1 "
            "AND item_id = (SELECT id FROM Bag WHERE code = ?2)", {document, baggage});
    // документ удаляется, только если в нём не осталось других мест
    run(db, "DELETE FROM History WHERE doc_id = ?1 "
            "AND NOT EXISTS(SELECT 1 FROM DispatchLine WHERE doc_id = ?1)", {document});
    run(db, "DELETE FROM Dispatch WHERE id = ?1 "
            "AND NOT EXISTS(SELECT 1 FROM DispatchLine WHERE doc_id = ?1)", {document});
    run(db, "DELETE FROM Bag WHERE code = ?1 "
            "AND NOT EXISTS(SELECT 1 FROM DispatchLine WHERE item_id = Bag.id)", {baggage});
    dropOrphanPassengers(db);
    transaction.commit();
    return 0;
}

std::vector<DBData> DBOperations::ReadAllFromDB()
{
    std::vector<DBData> results;
    Query query(db, "SELECT code, flight, person, kg, reason FROM Cards ORDER BY id, code");
    while (query.next()) {
        results.push_back(toData(query));
    }
    return results;
}
