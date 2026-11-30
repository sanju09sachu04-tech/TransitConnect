#include "database/SimulationRepository.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>

bool SimulationRepository::addSimulation(
    const SimulationRecord &record)
{
    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO simulations ("
        "analysis_datetime, first_trip_id, connecting_trip_id, "
        "expected_delay, transfer_buffer, available_minutes, "
        "remaining_minutes, risk_category, recommendation"
        ") VALUES ("
        ":dateTime, :firstTrip, :connectingTrip, "
        ":delay, :buffer, :available, :remaining, "
        ":risk, :recommendation)"
    );

    query.bindValue(
        ":dateTime",
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")
    );

    query.bindValue(":firstTrip", record.firstTripId);
    query.bindValue(":connectingTrip", record.connectingTripId);
    query.bindValue(":delay", record.expectedDelay);
    query.bindValue(":buffer", record.transferBuffer);
    query.bindValue(":available", record.availableMinutes);
    query.bindValue(":remaining", record.remainingMinutes);
    query.bindValue(":risk", record.riskCategory);
    query.bindValue(":recommendation", record.recommendation);

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return false;
    }

    errorMessage.clear();
    return true;
}

QList<SimulationRecord>
SimulationRepository::getAllSimulations()
{
    QList<SimulationRecord> records;

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return records;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT s.simulation_id, s.analysis_datetime, "
        "s.first_trip_id, s.connecting_trip_id, "
        "t1.service_number, t2.service_number, "
        "s.expected_delay, s.transfer_buffer, "
        "s.available_minutes, s.remaining_minutes, "
        "s.risk_category, s.recommendation "
        "FROM simulations s "
        "LEFT JOIN bus_trips t1 ON s.first_trip_id = t1.trip_id "
        "LEFT JOIN bus_trips t2 ON s.connecting_trip_id = t2.trip_id "
        "ORDER BY s.simulation_id DESC"
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return records;
    }

    while (query.next()) {
        SimulationRecord record;

        record.simulationId = query.value(0).toInt();
        record.analysisDateTime = query.value(1).toString();
        record.firstTripId = query.value(2).toInt();
        record.connectingTripId = query.value(3).toInt();
        record.firstServiceNumber = query.value(4).toString();
        record.connectingServiceNumber = query.value(5).toString();
        record.expectedDelay = query.value(6).toInt();
        record.transferBuffer = query.value(7).toInt();
        record.availableMinutes = query.value(8).toInt();
        record.remainingMinutes = query.value(9).toInt();
        record.riskCategory = query.value(10).toString();
        record.recommendation = query.value(11).toString();

        records.append(record);
    }

    errorMessage.clear();
    return records;
}

QString SimulationRepository::lastError() const
{
    return errorMessage;
}