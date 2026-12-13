#pragma once

#include <QSqlDatabase>
#include <QString>

class DatabaseManager {
public:
    DatabaseManager();
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool openDatabase();
    void closeDatabase();

    bool isOpen() const;
    QSqlDatabase database() const;
    QString lastError() const;
    QString databaseFilePath() const;

private:
    bool createTables();

    QSqlDatabase m_database;
    QString m_connectionName;
    QString m_lastError;
    QString m_databaseFilePath;
};
