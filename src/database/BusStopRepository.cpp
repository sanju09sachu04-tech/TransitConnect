
#include "database/BusStopRepository.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

namespace
{
    QSqlDatabase getDatabase()
    {
        return QSqlDatabase::database("TransitConnectConnection");
    }
}

bool BusStopRepository::addStop(const BusStop &stop)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO bus_stops "
        "(stop_name, city, description) "
        "VALUES (:name, :city, :description)"
    );

    query.bindValue(":name", stop.stopName.trimmed());
    query.bindValue(":city", stop.city.trimmed());
    query.bindValue(":description", stop.description);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<BusStop> BusStopRepository::getAllStops()
{
    QList<BusStop> stops;

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return stops;
    }

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT stop_id, stop_name, city, description "
        "FROM bus_stops ORDER BY city, stop_name"
    )) {
        errorMessage = query.lastError().text();
        return stops;
    }

    while (query.next()) {
        BusStop stop;

        stop.stopId = query.value(0).toInt();
        stop.stopName = query.value(1).toString();
        stop.city = query.value(2).toString();
        stop.description = query.value(3).toString();

        stops.append(stop);
    }

    errorMessage.clear();
    return stops;
}

bool BusStopRepository::updateStop(const BusStop &stop)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "UPDATE bus_stops "
        "SET stop_name = :name, "
        "city = :city, "
        "description = :description "
        "WHERE stop_id = :id"
    );

    query.bindValue(":name", stop.stopName.trimmed());
    query.bindValue(":city", stop.city.trimmed());
    query.bindValue(":description", stop.description);
    query.bindValue(":id", stop.stopId);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMessage = "No bus stop was updated.";
        return false;
    }

    errorMessage.clear();
    return true;
}

bool BusStopRepository::deleteStop(int stopId)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "DELETE FROM bus_stops WHERE stop_id = :id"
    );

    query.bindValue(":id", stopId);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMessage = "Bus stop not found.";
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<BusStop> BusStopRepository::searchStops(
    const QString &keyword)
{
    QList<BusStop> stops;

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return stops;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT stop_id, stop_name, city, description "
        "FROM bus_stops "
        "WHERE stop_name LIKE :keyword "
        "OR city LIKE :keyword "
        "ORDER BY city, stop_name"
    );

    query.bindValue(
        ":keyword",
        "%" + keyword.trimmed() + "%"
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return stops;
    }

    while (query.next()) {
        BusStop stop;

        stop.stopId = query.value(0).toInt();
        stop.stopName = query.value(1).toString();
        stop.city = query.value(2).toString();
        stop.description = query.value(3).toString();

        stops.append(stop);
    }

    errorMessage.clear();
    return stops;
}

QString BusStopRepository::lastError() const
{
    return errorMessage;
}
