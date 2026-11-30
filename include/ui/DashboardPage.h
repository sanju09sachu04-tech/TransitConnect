#ifndef DASHBOARDPAGE_H
#define DASHBOARDPAGE_H

#include <QWidget>

class QLabel;
class QChartView;
class QTableWidget;

class DashboardPage : public QWidget
{
public:
    explicit DashboardPage(QWidget *parent = nullptr);

private:
    QLabel *stopsValue;
    QLabel *routesValue;
    QLabel *tripsValue;
    QLabel *simulationsValue;

    QLabel *lowRiskValue;
    QLabel *mediumRiskValue;
    QLabel *highRiskValue;

    QChartView *riskChartView;
    QTableWidget *recentSimulationsTable;

    void setupUI();
    void loadDashboardData();
};

#endif