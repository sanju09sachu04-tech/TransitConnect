#ifndef SIMULATIONRECORD_H
#define SIMULATIONRECORD_H

#include <QString>

struct SimulationRecord
{
    int simulationId = 0;

    QString analysisDateTime;

    int firstTripId = 0;
    int connectingTripId = 0;

    QString firstServiceNumber;
    QString connectingServiceNumber;

    int expectedDelay = 0;
    int transferBuffer = 0;

    int availableMinutes = 0;
    int remainingMinutes = 0;

    QString riskCategory;
    QString recommendation;
};

#endif