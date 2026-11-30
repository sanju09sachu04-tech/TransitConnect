
#include "database/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QFileInfo>

DatabaseManager::DatabaseManager()
{
}

bool DatabaseManager::openDatabase(const QString &databasePath)
{
    if (database.isOpen()) {
        return true;
    }

    const QString connectionName = "TransitConnectConnection";

    if (QSqlDatabase::contains(connectionName)) {
        database = QSqlDatabase::database(connectionName);
    } else {
        database = QSqlDatabase::addDatabase(
            "QSQLITE", connectionName
        );
    }

    database.setDatabaseName(databasePath);

    if (!database.open()) {
        errorMessage = database.lastError().text();
        return false;
    }

    QSqlQuery query(database);

    if (!query.exec("PRAGMA foreign_keys = ON")) {
        errorMessage = query.lastError().text();
        database.close();
        return false;
    }

    return true;
}

bool DatabaseManager::isOpen() const
{
    return database.isOpen();
}

void DatabaseManager::closeDatabase()
{
    if (database.isOpen()) {
        database.close();
    }
}

QString DatabaseManager::lastError() const
{
    return errorMessage;
}
