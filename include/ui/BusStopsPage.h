
#ifndef BUSSTOPSPAGE_H
#define BUSSTOPSPAGE_H

#include <QWidget>
#include "database/BusStopRepository.h"

class QLineEdit;
class QTableWidget;
class QLabel;
class BusStopsPage : public QWidget
{
public:
    explicit BusStopsPage(QWidget *parent = nullptr);

private:
    BusStopRepository repository;

    QLineEdit *nameInput;
    QLineEdit *cityInput;
    QLineEdit *descriptionInput;
    QLineEdit *searchInput;

    QTableWidget *stopsTable;

    void setupUI();
    void loadStops();
    void searchStops();
    void addStop();
    void updateStop();
    void deleteStop();
    void clearForm();
};

#endif
