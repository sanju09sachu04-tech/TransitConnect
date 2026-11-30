
#ifndef JOURNEY_H
#define JOURNEY_H

#include <QString>

struct Journey
{
    int firstTripId = 0;
    int connectingTripId = 0;

    QString firstServiceNumber;
    QString connectingServiceNumber;

    QString sourceStop;
    QString transferStop;
    QString destinationStop;

    QString departureTime;
    QString arrivalTime;
    QString firstArrivalTime;

    int waitingMinutes = 0;
    int totalJourneyMinutes = 0;
    int transferStopId = 0;

    bool isDirect = true;
};

#endif
