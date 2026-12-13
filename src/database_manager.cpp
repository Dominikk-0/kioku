#include "database_manager.hpp"

#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

DatabaseManager::DatabaseManager() : m_connectionName(QStringLiteral("kioku_connection")) {}

DatabaseManager::~DatabaseManager() {
    closeDatabase();
}

bool DatabaseManager::openDatabase() {

}

void DatabaseManager::closeDatabase() {

}

bool DatabaseManager::isOpen() const {
    return m_database.isOpen();
}

QSqlDatabase DatabaseManager::database() const {
    return m_database;
}

QString DatabaseManager::lastError() const {
    return m_lastError;
}

QString DatabaseManager::databaseFilePath() const {
    return m_databaseFilePath;
}

bool DatabaseManager::createTables() {

}
