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
    QString errorText;

	{
        QSqlQuery query(m_database);
        const QString createTasksTable = QStringLiteral(
            "CREATE TABLE IF NOT EXISTS tasks ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "title TEXT NOT NULL, "
            "subject TEXT NOT NULL DEFAULT '', "
            "deadline TEXT NOT NULL, "
            "priority INTEGER NOT NULL DEFAULT 2, "
            "status INTEGER NOT NULL DEFAULT 0"
            ")");

        if (!query.exec(createTasksTable)) {
            errorText = query.lastError().text();
        } else if (!query.exec(QStringLiteral(
						"CREATE INDEX IF NOT EXISTS idx_tasks_deadline ON tasks(deadline)"))) {
            errorText = query.lastError().text();
        }
    }

    if (!errorText.isEmpty()) {
        m_lastError = QStringLiteral("Could not create the tasks table or index: %1").arg(errorText);
        return false;
    }

    return true;
}
