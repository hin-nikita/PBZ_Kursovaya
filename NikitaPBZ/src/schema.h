#ifndef SCHEMA_H
#define SCHEMA_H

// Структура базы в третьей нормальной форме.
// Справочники: Agent, Passenger, Flight, Bag. Факты: Dispatch, DispatchLine, History.
inline constexpr const char *kSchema = R"sql(
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS Agent(
    id INTEGER PRIMARY KEY,
    label TEXT NOT NULL CHECK(trim(label) <> ''));

CREATE TABLE IF NOT EXISTS Passenger(
    id INTEGER PRIMARY KEY,
    label TEXT NOT NULL CHECK(trim(label) <> ''),
    phone TEXT UNIQUE CHECK(phone IS NULL OR length(phone) = 13));

CREATE TABLE IF NOT EXISTS Flight(
    id INTEGER PRIMARY KEY,
    label TEXT NOT NULL UNIQUE CHECK(trim(label) <> ''));

CREATE TABLE IF NOT EXISTS Bag(
    id INTEGER PRIMARY KEY,
    code TEXT NOT NULL UNIQUE CHECK(length(code) = 10 AND code NOT GLOB '*[^0-9]*'),
    reason TEXT NOT NULL CHECK(trim(reason) <> ''),
    group_id INTEGER NOT NULL REFERENCES Flight(id));

CREATE TABLE IF NOT EXISTS Dispatch(
    id INTEGER PRIMARY KEY,
    person_id INTEGER NOT NULL REFERENCES Passenger(id),
    agent_id INTEGER NOT NULL REFERENCES Agent(id),
    opened TEXT NOT NULL CHECK(date(opened, '+0 days') IS opened),
    closed TEXT CHECK(closed IS NULL OR
        (date(closed, '+0 days') IS closed AND closed >= opened)));

CREATE TABLE IF NOT EXISTS DispatchLine(
    doc_id INTEGER NOT NULL REFERENCES Dispatch(id),
    item_id INTEGER NOT NULL REFERENCES Bag(id),
    kg INTEGER NOT NULL CHECK(typeof(kg) = 'integer' AND kg >= 0),
    PRIMARY KEY(doc_id, item_id));

CREATE TABLE IF NOT EXISTS History(
    id INTEGER PRIMARY KEY,
    doc_id INTEGER NOT NULL REFERENCES Dispatch(id),
    action TEXT NOT NULL CHECK(action IN ('OPEN', 'CLOSE')),
    stamp TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE(doc_id, action));

CREATE INDEX IF NOT EXISTS ix_period ON Dispatch(opened, agent_id);
CREATE INDEX IF NOT EXISTS ix_item ON DispatchLine(item_id);

CREATE VIEW IF NOT EXISTS Journal AS
    SELECT e.id, p.label AS person, a.label AS agent, g.label AS grp,
           i.code, d.kg, e.opened, e.closed
    FROM Dispatch e
    JOIN Passenger p ON p.id = e.person_id
    JOIN Agent a ON a.id = e.agent_id
    JOIN DispatchLine d ON d.doc_id = e.id
    JOIN Bag i ON i.id = d.item_id
    JOIN Flight g ON g.id = i.group_id;

CREATE VIEW IF NOT EXISTS Cards AS
    SELECT j.id, j.code, j.grp AS flight, j.person, j.kg, b.reason
    FROM Journal j JOIN Bag b ON b.code = j.code
    WHERE j.closed IS NULL;

CREATE TRIGGER IF NOT EXISTS reserve BEFORE INSERT ON DispatchLine
    WHEN EXISTS(SELECT 1 FROM DispatchLine d JOIN Dispatch e ON d.doc_id = e.id
                JOIN Dispatch n ON n.id = NEW.doc_id
                WHERE d.item_id = NEW.item_id
                  AND (e.closed IS NULL OR e.closed >= n.opened))
      OR EXISTS(SELECT 1 FROM Dispatch WHERE id = NEW.doc_id AND closed IS NOT NULL)
    BEGIN SELECT RAISE(ABORT, 'Ресурс занят или документ закрыт'); END;

CREATE TRIGGER IF NOT EXISTS log_open AFTER INSERT ON Dispatch
    BEGIN INSERT INTO History(doc_id, action) VALUES(NEW.id, 'OPEN'); END;

CREATE TRIGGER IF NOT EXISTS log_close AFTER UPDATE OF closed ON Dispatch
    WHEN OLD.closed IS NULL AND NEW.closed IS NOT NULL
    BEGIN INSERT INTO History(doc_id, action) VALUES(NEW.id, 'CLOSE'); END;

CREATE TRIGGER IF NOT EXISTS lock_doc BEFORE UPDATE ON Dispatch
    WHEN OLD.closed IS NOT NULL OR NEW.opened <> OLD.opened
    BEGIN SELECT RAISE(ABORT, 'Изменение запрещено'); END;

CREATE TRIGGER IF NOT EXISTS lock_ref BEFORE UPDATE ON DispatchLine
    WHEN NEW.doc_id <> OLD.doc_id OR NEW.item_id <> OLD.item_id
      OR EXISTS(SELECT 1 FROM Dispatch WHERE id = OLD.doc_id AND closed IS NOT NULL)
    BEGIN SELECT RAISE(ABORT, 'Позиция защищена'); END;

CREATE TRIGGER IF NOT EXISTS keep_line BEFORE DELETE ON DispatchLine
    WHEN EXISTS(SELECT 1 FROM Dispatch WHERE id = OLD.doc_id AND closed IS NOT NULL)
    BEGIN SELECT RAISE(ABORT, 'Удаление позиции запрещено'); END;
)sql";

#endif // SCHEMA_H
