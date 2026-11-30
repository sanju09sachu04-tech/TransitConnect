
#include "database/BusRouteRepository.h"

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

bool BusRouteRepository::addRoute(const BusRoute &route)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO bus_routes "
        "(route_code, route_name, source_stop_id, "
        "destination_stop_id, is_active) "
        "VALUES (:code, :name, :source, :destination, :active)"
    );

    query.bindValue(":code", route.routeCode.trimmed());
    query.bindValue(":name", route.routeName.trimmed());
    query.bindValue(":source", route.sourceStopId);
    query.bindValue(":destination", route.destinationStopId);
    query.bindValue(":active", route.isActive ? 1 : 0);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<BusRoute> BusRouteRepository::getAllRoutes()
{
    QList<BusRoute> routes;

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return routes;
    }

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT route_id, route_code, route_name, "
        "source_stop_id, destination_stop_id, is_active "
        "FROM bus_routes ORDER BY route_code"
    )) {
        errorMessage = query.lastError().text();
        return routes;
    }

    while (query.next()) {
        BusRoute route;

        route.routeId = query.value(0).toInt();
        route.routeCode = query.value(1).toString();
        route.routeName = query.value(2).toString();
        route.sourceStopId = query.value(3).toInt();
        route.destinationStopId = query.value(4).toInt();
        route.isActive = query.value(5).toInt() == 1;

        routes.append(route);
    }

    errorMessage.clear();
    return routes;
}

bool BusRouteRepository::updateRoute(const BusRoute &route)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "UPDATE bus_routes SET "
        "route_code = :code, "
        "route_name = :name, "
        "source_stop_id = :source, "
        "destination_stop_id = :destination, "
        "is_active = :active "
        "WHERE route_id = :id"
    );

    query.bindValue(":code", route.routeCode.trimmed());
    query.bindValue(":name", route.routeName.trimmed());
    query.bindValue(":source", route.sourceStopId);
    query.bindValue(":destination", route.destinationStopId);
    query.bindValue(":active", route.isActive ? 1 : 0);
    query.bindValue(":id", route.routeId);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMessage = "No bus route was updated.";
        return false;
    }

    errorMessage.clear();
    return true;
}

bool BusRouteRepository::deleteRoute(int routeId)
{
    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "DELETE FROM bus_routes WHERE route_id = :id"
    );

    query.bindValue(":id", routeId);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        errorMessage = "Bus route not found.";
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<BusRoute> BusRouteRepository::searchRoutes(
    const QString &keyword)
{
    QList<BusRoute> routes;

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return routes;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT route_id, route_code, route_name, "
        "source_stop_id, destination_stop_id, is_active "
        "FROM bus_routes "
        "WHERE route_code LIKE :keyword "
        "OR route_name LIKE :keyword "
        "ORDER BY route_code"
    );

    query.bindValue(
        ":keyword",
        "%" + keyword.trimmed() + "%"
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return routes;
    }

    while (query.next()) {
        BusRoute route;

        route.routeId = query.value(0).toInt();
        route.routeCode = query.value(1).toString();
        route.routeName = query.value(2).toString();
        route.sourceStopId = query.value(3).toInt();
        route.destinationStopId = query.value(4).toInt();
        route.isActive = query.value(5).toInt() == 1;

        routes.append(route);
    }

    errorMessage.clear();
    return routes;
}

QString BusRouteRepository::lastError() const
{
    return errorMessage;
}
