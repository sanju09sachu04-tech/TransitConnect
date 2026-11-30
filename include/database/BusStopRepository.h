
#ifndef BUSSTOPREPOSITORY_H
#define BUSSTOPREPOSITORY_H

#include "models/BusStop.h"
#include <QList>
#include <QString>

class BusStopRepository
{
public:
    bool addStop(const BusStop &stop);
    QList<BusStop> getAllStops();
    bool updateStop(const BusStop &stop);
    bool deleteStop(int stopId);
    QList<BusStop> searchStops(const QString &keyword);

    QString lastError() const;

private:
    QString errorMessage;
};

#endif
