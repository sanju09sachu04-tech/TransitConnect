
#ifndef BUSTRIPREPOSITORY_H
#define BUSTRIPREPOSITORY_H

#include "models/BusTrip.h"
#include <QList>
#include <QString>

class BusTripRepository
{
public:
    bool addTrip(const BusTrip &trip);

    QList<BusTrip> getAllTrips();

    bool updateTrip(const BusTrip &trip);

    bool deleteTrip(int tripId);

    QList<BusTrip> searchTrips(const QString &keyword);

    QString lastError() const;

private:
    QString errorMessage;
};

#endif
