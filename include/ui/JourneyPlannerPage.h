#ifndef JOURNEYPLANNERPAGE_H
#define JOURNEYPLANNERPAGE_H

#include <QWidget>
#include "services/JourneyPlannerService.h"

class QComboBox;
class QDateTimeEdit;
class QTableWidget;
class QLabel;

class JourneyPlannerPage : public QWidget
{
public:
    explicit JourneyPlannerPage(QWidget *parent = nullptr);

private:
    JourneyPlannerService service;

    QComboBox *sourceCombo;
    QComboBox *destinationCombo;
    QDateTimeEdit *departureInput;

    QTableWidget *resultsTable;
    QTableWidget *alternativesTable;

    QLabel *statusLabel;

    void setupUI();
    void loadStops();
    void searchJourneys();
    void showAlternativeJourneys(int transferStopId,
                                 int destinationStopId,
                                 const QDateTime &afterTime);
};

#endif