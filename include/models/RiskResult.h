#ifndef RISKRESULT_H
#define RISKRESULT_H

#include <QString>

struct RiskResult
{
    int availableMinutes = 0;
    int expectedDelay = 0;
    int transferBuffer = 0;
    int remainingMinutes = 0;

    QString riskCategory;
    QString recommendation;
};

#endif