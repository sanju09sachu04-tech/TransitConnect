
#include "database/BusTripRepository.h"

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

bool BusTripRepository::addTrip(const BusTrip &trip)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO bus_trips "
        "(route_id, service_number, departure_stop_id, "
        "destination_stop_id, departure_datetime, "
        "arrival_datetime, operating_days, description) "
        "VALUES "
        "(:route, :service, :departure, :destination, "
        ":departureTime, :arrivalTime, :days, :description)"
    );

    query.bindValue(":route", trip.routeId);
    query.bindValue(":service", trip.serviceNumber.trimmed());
    query.bindValue(":departure", trip.departureStopId);
    query.bindValue(":destination", trip.destinationStopId);
    query.bindValue(":departureTime", trip.departureDateTime);
    query.bindValue(":arrivalTime", trip.arrivalDateTime);
    query.bindValue(":days", trip.operatingDays);
    query.bindValue(":description", trip.description);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<BusTrip> BusTripRepository::getAllTrips()
{
    QList<BusTrip> trips;

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return trips;
    }

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT trip_id, route_id, service_number, "
        "departure_stop_id, destination_stop_id, "
        "departure_datetime, arrival_datetime, "
        "operating_days, description "
        "FROM bus_trips ORDER BY departure_datetime"
    )) {
        errorMessage = query.lastError().text();
        return trips;
    }

    while (query.next()) {
        BusTrip trip;

        trip.tripId = query.value(0).toInt();
        trip.routeId = query.value(1).toInt();
        trip.serviceNumber = query.value(2).toString();
        trip.departureStopId = query.value(3).toInt();
        trip.destinationStopId = query.value(4).toInt();
        trip.departureDateTime = query.value(5).toString();
        trip.arrivalDateTime = query.value(6).toString();
        trip.operatingDays = query.value(7).toString();
        trip.description = query.value(8).toString();

        trips.append(trip);
    }

    errorMessage.clear();
    return trips;
}

bool BusTripRepository::updateTrip(const BusTrip &trip)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "UPDATE bus_trips SET "
        "route_id = :route, "
        "service_number = :service, "
        "departure_stop_id = :departure, "
        "destination_stop_id = :destination, "
        "departure_datetime = :departureTime, "
        "arrival_datetime = :arrivalTime, "
        "operating_days = :days, "
        "description = :description "
        "WHERE trip_id = :id" 
    );

    query.bindValue(":route", trip.routeId);
    query.bindValue(":service", trip.serviceNumber.trimmed());
    query.bindValue(":departure", trip.departureStopId);
    query.bindValue(":destination", trip.destinationStopId);
    query.bindValue(":departureTime", trip.departureDateTime);
    query.bindValue(":arrivalTime", trip.arrivalDateTime);
    query.bindValue(":days", trip.operatingDays);
    query.bindValue(":description", trip.description);
    query.bindValue(":id", trip.tripId);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMessage = "No trip was updated.";
        return false;
    }

    errorMessage.clear();
    return true;
}

bool BusTripRepository::deleteTrip(int tripId)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "DELETE FROM bus_trips WHERE trip_id = :id"
    );

    query.bindValue(":id", tripId);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMessage = "Trip not found.";
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<BusTrip> BusTripRepository::searchTrips(
    const QString &keyword)
{
    QList<BusTrip> trips;

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return trips;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT trip_id, route_id, service_number, "
        "departure_stop_id, destination_stop_id, "
        "departure_datetime, arrival_datetime, "
        "operating_days, description "
        "FROM bus_trips "
        "WHERE service_number LIKE :keyword "
        "OR description LIKE :keyword "
        "ORDER BY departure_datetime"
    );

    query.bindValue(
        ":keyword", "%" + keyword.trimmed() + "%"
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return trips;
    }

    while (query.next()) {
        BusTrip trip;

        trip.tripId = query.value(0).toInt();
        trip.routeId = query.value(1).toInt();
        trip.serviceNumber = query.value(2).toString();
        trip.departureStopId = query.value(3).toInt();
        trip.destinationStopId = query.value(4).toInt();
        trip.departureDateTime = query.value(5).toString();
        trip.arrivalDateTime = query.value(6).toString();
        trip.operatingDays = query.value(7).toString();
        trip.description = query.value(8).toString();

        trips.append(trip);
    }

    errorMessage.clear();
    return trips;
}

QString BusTripRepository::lastError() const
{
    return errorMessage;
}
