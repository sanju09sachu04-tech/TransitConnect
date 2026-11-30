
#ifndef BUSROUTESPAGE_H
#define BUSROUTESPAGE_H

#include <QWidget>
#include "database/BusRouteRepository.h"

class QLineEdit;
class QComboBox;
class QCheckBox;
class QTableWidget;

class BusRoutesPage : public QWidget
{
public:
    explicit BusRoutesPage(QWidget *parent = nullptr);

private:
    BusRouteRepository repository;

    QLineEdit *codeInput;
    QLineEdit *nameInput;
    QLineEdit *searchInput;

    QComboBox *sourceCombo;
    QComboBox *destinationCombo;

    QCheckBox *activeCheckBox;

    QTableWidget *routesTable;

    void setupUI();
    void loadStops();
    void loadRoutes();
    void searchRoutes();
    void addRoute();
    void updateRoute();
    void deleteRoute();
    void clearForm();
};

#endif
