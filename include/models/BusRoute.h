
#ifndef BUSROUTE_H
#define BUSROUTE_H

#include <QString>

struct BusRoute
{
    int routeId = 0;
    QString routeCode;
    QString routeName;
    int sourceStopId = 0;
    int destinationStopId = 0;
    bool isActive = true;
};

#endif
