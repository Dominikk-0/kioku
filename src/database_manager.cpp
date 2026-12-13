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
    if (m_database.isOpen())
        return true;

    m_lastError.clear();

    closeDatabase();

    QString dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    if (dataDirectory.isEmpty()) {
        dataDirectory = QDir::currentPath();
	}

    if (!QDir().mkpath(dataDirectory)) {
        m_lastError = 
			QStringLiteral("Could not create the application data directory: %1").arg(dataDirectory);
        return false;
    }

    m_databaseFilePath = QDir(dataDirectory).filePath(QStringLiteral("kioku.db"));

    m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_database.setDatabaseName(m_databaseFilePath);

    if (!m_database.open()) {
        m_lastError = m_database.lastError().text();
        closeDatabase();
        return false;
    }

    if (!createTables()) {
        closeDatabase();
        return false;
    }

    return true;
}

void DatabaseManager::closeDatabase() {
    if (m_database.isValid()) {
        m_database.close();
        m_database = QSqlDatabase();
    }

    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
	}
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
