
#ifndef BUSTRIPSPAGE_H
#define BUSTRIPSPAGE_H

#include <QWidget>
#include "database/BusTripRepository.h"
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>

class QLineEdit;
class QComboBox;
class QDateTimeEdit;
class QTableWidget;


class BusTripsPage : public QWidget
{
public:
    explicit BusTripsPage(QWidget *parent = nullptr);

private:
    BusTripRepository repository;

    QLineEdit *serviceInput;
    QComboBox *routeCombo;
    QComboBox *departureCombo;
    QComboBox *destinationCombo;

    QDateTimeEdit *departureTimeInput;
    QDateTimeEdit *arrivalTimeInput;

    QComboBox *operatingDaysCombo;
    QLineEdit *descriptionInput;
    QLineEdit *searchInput;

    QTableWidget *tripsTable;

    void setupUI();
    void loadRoutes();
    void loadStops();
    void loadTrips();
    void searchTrips();

    void addTrip();
    void updateTrip();
    void deleteTrip();
    void clearForm();
    void exportTripsCSV();
};

#endif
