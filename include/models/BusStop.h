
#ifndef BUSSTOP_H
#define BUSSTOP_H

#include <QString>

struct BusStop
{
    int stopId = 0;
    QString stopName;
    QString city;
    QString description;
};

#endif
