#ifndef SIMULATIONREPOSITORY_H
#define SIMULATIONREPOSITORY_H

#include "models/SimulationRecord.h"
#include <QList>
#include <QString>

class SimulationRepository
{
public:
    bool addSimulation(const SimulationRecord &record);

    QList<SimulationRecord> getAllSimulations();

    QString lastError() const;

private:
    QString errorMessage;
};

#endif