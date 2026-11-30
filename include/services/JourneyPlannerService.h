#ifndef JOURNEYPLANNERSERVICE_H
#define JOURNEYPLANNERSERVICE_H

#include "models/Journey.h"

#include <QDateTime>
#include <QList>

class JourneyPlannerService
{
public:
    QList<Journey> findJourneys(
        int sourceStopId,
        int destinationStopId,
        const QDateTime &earliestDeparture
    );

    // Find alternative connecting buses.
    QList<Journey> findAlternativeJourneys(
        int transferStopId,
        int destinationStopId,
        const QDateTime &afterTime
    );

    QString lastError() const;

private:
    QString errorMessage;
};

#endif