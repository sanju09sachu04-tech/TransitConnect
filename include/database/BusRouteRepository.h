
#ifndef BUSROUTEREPOSITORY_H
#define BUSROUTEREPOSITORY_H

#include "models/BusRoute.h"
#include <QList>
#include <QString>

class BusRouteRepository
{
public:
    bool addRoute(const BusRoute &route);
    QList<BusRoute> getAllRoutes();
    bool updateRoute(const BusRoute &route);
    bool deleteRoute(int routeId);
    QList<BusRoute> searchRoutes(const QString &keyword);

    QString lastError() const;

private:
    QString errorMessage;
};

#endif
