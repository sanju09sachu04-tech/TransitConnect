#ifndef SIMULATIONHISTORYPAGE_H
#define SIMULATIONHISTORYPAGE_H

#include <QWidget>
#include "database/SimulationRepository.h"

class QTableWidget;
class QLabel;
class QPushButton;

class SimulationHistoryPage : public QWidget
{
public:
    explicit SimulationHistoryPage(QWidget *parent = nullptr);

private:
    SimulationRepository repository;

    QTableWidget *historyTable;
    QLabel *statusLabel;

    void setupUI();
    void loadHistory();
    void exportCSV();
};

#endif