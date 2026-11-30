
#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>

class DatabaseManager
{
public:
    DatabaseManager();

    bool openDatabase(const QString &databasePath);
    bool isOpen() const;
    void closeDatabase();

    QString lastError() const;

private:
    QSqlDatabase database;
    QString errorMessage;
};

#endif
