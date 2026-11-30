
#ifndef BUSTRIP_H
#define BUSTRIP_H

#include <QString>

struct BusTrip
{
    int tripId = 0;
    int routeId = 0;

    QString serviceNumber;
    int departureStopId = 0;
    int destinationStopId = 0;

    QString departureDateTime;
    QString arrivalDateTime;

    QString operatingDays = "Daily";
    QString description;
};

#endif
