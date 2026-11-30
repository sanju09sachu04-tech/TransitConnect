
#include "services/JourneyPlannerService.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QSet>
#include <algorithm>

namespace
{
    QSqlDatabase getDatabase()
    {
        return QSqlDatabase::database("TransitConnectConnection");
    }

    struct TripRecord
    {
        int tripId;
        QString serviceNumber;
        int departureStop;
        int destinationStop;
        QDateTime departure;
        QDateTime arrival;
    };
}

QList<Journey> JourneyPlannerService::findJourneys(
    int sourceStopId,
    int destinationStopId,
    const QDateTime &earliestDeparture)
{
    QList<Journey> journeys;
    errorMessage.clear();

    if (sourceStopId <= 0 || destinationStopId <= 0 ||
        sourceStopId == destinationStopId ||
        !earliestDeparture.isValid()) {
        errorMessage = "Please select valid source, destination and departure time.";
        return journeys;
    }

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return journeys;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT trip_id, service_number, departure_stop_id, "
        "destination_stop_id, departure_datetime, arrival_datetime "
        "FROM bus_trips "
        "WHERE departure_datetime >= :time "
        "ORDER BY departure_datetime"
    );

    query.bindValue(
        ":time",
        earliestDeparture.toString("yyyy-MM-dd HH:mm")
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return journeys;
    }

    QList<TripRecord> trips;

    while (query.next()) {
        TripRecord trip;

        trip.tripId = query.value(0).toInt();
        trip.serviceNumber = query.value(1).toString();
        trip.departureStop = query.value(2).toInt();
        trip.destinationStop = query.value(3).toInt();

        trip.departure = QDateTime::fromString(
            query.value(4).toString(),
            "yyyy-MM-dd HH:mm"
        );

        trip.arrival = QDateTime::fromString(
            query.value(5).toString(),
            "yyyy-MM-dd HH:mm"
        );

        if (trip.departure.isValid() &&
            trip.arrival.isValid()) {
            trips.append(trip);
        }
    }

    // Find direct journeys.
    for (const TripRecord &first : trips) {
        if (first.departureStop != sourceStopId ||
            first.destinationStop != destinationStopId) {
            continue;
        }

        Journey journey;

        journey.firstTripId = first.tripId;
        journey.firstServiceNumber = first.serviceNumber;
        journey.departureTime =
            first.departure.toString("yyyy-MM-dd HH:mm");
        journey.arrivalTime =
            first.arrival.toString("yyyy-MM-dd HH:mm");

        journey.totalJourneyMinutes =
            first.departure.secsTo(first.arrival) / 60;

        journey.isDirect = true;

        journeys.append(journey);
    }

    // Find journeys with one transfer.
    const int transferBufferMinutes = 5;
    const int maximumWaitingMinutes = 180;

    for (const TripRecord &first : trips) {
        if (first.departureStop != sourceStopId)
            continue;

        for (const TripRecord &second : trips) {
            if (second.departureStop != first.destinationStop ||
                second.destinationStop != destinationStopId ||
                second.tripId == first.tripId) {
                continue;
            }

            if (second.departure < first.arrival.addSecs(
                    transferBufferMinutes * 60)) {
                continue;
            }

            int waitingMinutes =
                first.arrival.secsTo(second.departure) / 60;

            if (waitingMinutes > maximumWaitingMinutes)
                continue;

            if (second.arrival <= first.departure)
                continue;

            Journey journey;

            journey.firstTripId = first.tripId;
            journey.connectingTripId = second.tripId;

            journey.firstServiceNumber = first.serviceNumber;
            journey.connectingServiceNumber = second.serviceNumber;
            journey.transferStopId = first.destinationStop;

journey.firstArrivalTime =
    first.arrival.toString("yyyy-MM-dd HH:mm");

            journey.waitingMinutes = waitingMinutes;

            journey.departureTime =
                first.departure.toString("yyyy-MM-dd HH:mm");

            journey.arrivalTime =
                second.arrival.toString("yyyy-MM-dd HH:mm");

            journey.totalJourneyMinutes =
                first.departure.secsTo(second.arrival) / 60;

            journey.isDirect = false;

            QSqlQuery stopQuery(db);

            stopQuery.prepare(
                "SELECT stop_name FROM bus_stops "
                "WHERE stop_id = :id"
            );

            stopQuery.bindValue(":id", first.destinationStop);

            if (stopQuery.exec() && stopQuery.next())
                journey.transferStop = stopQuery.value(0).toString();

            journeys.append(journey);
        }
    }

    std::sort(
        journeys.begin(),
        journeys.end(),
        [](const Journey &a, const Journey &b) {
            return a.departureTime < b.departureTime;
        }
    );

    return journeys;
}

QString JourneyPlannerService::lastError() const
{
    return errorMessage;
}
QList<Journey> JourneyPlannerService::findAlternativeJourneys(
    int transferStopId,
    int destinationStopId,
    const QDateTime &afterTime)
{
    QList<Journey> alternatives;
    errorMessage.clear();

    if (transferStopId <= 0 ||
        destinationStopId <= 0 ||
        transferStopId == destinationStopId ||
        !afterTime.isValid()) {
        errorMessage = "Please provide valid transfer stop, destination and time.";
        return alternatives;
    }

    QSqlDatabase db = getDatabase();

    if (!db.isOpen()) {
        errorMessage = "Database connection is not open.";
        return alternatives;
    }

    QSqlQuery query(db);

    query.prepare(
        "SELECT trip_id, service_number, departure_datetime, "
        "arrival_datetime "
        "FROM bus_trips "
        "WHERE departure_stop_id = :source "
        "AND destination_stop_id = :destination "
        "AND departure_datetime >= :time "
        "ORDER BY departure_datetime "
        "LIMIT 5"
    );

    query.bindValue(":source", transferStopId);
    query.bindValue(":destination", destinationStopId);
    query.bindValue(
        ":time",
        afterTime.toString("yyyy-MM-dd HH:mm")
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return alternatives;
    }

    while (query.next()) {
        QDateTime departure = QDateTime::fromString(
            query.value(2).toString(),
            "yyyy-MM-dd HH:mm"
        );

        QDateTime arrival = QDateTime::fromString(
            query.value(3).toString(),
            "yyyy-MM-dd HH:mm"
        );

        if (!departure.isValid() ||
            !arrival.isValid() ||
            arrival <= departure) {
            continue;
        }

        Journey journey;

        journey.connectingTripId = query.value(0).toInt();
        journey.connectingServiceNumber = query.value(1).toString();

        journey.departureTime =
            departure.toString("yyyy-MM-dd HH:mm");

        journey.arrivalTime =
            arrival.toString("yyyy-MM-dd HH:mm");

        journey.waitingMinutes =
            afterTime.secsTo(departure) / 60;

        journey.totalJourneyMinutes =
            departure.secsTo(arrival) / 60;

        journey.isDirect = false;

        alternatives.append(journey);
    }

    return alternatives;
}