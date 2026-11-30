#ifndef ANALYTICSPAGE_H
#define ANALYTICSPAGE_H

#include <QWidget>

class QLabel;
class QChartView;

class AnalyticsPage : public QWidget
{
public:
    explicit AnalyticsPage(QWidget *parent = nullptr);

private:
    QLabel *stopsCountLabel;
    QLabel *routesCountLabel;
    QLabel *tripsCountLabel;
    QLabel *simulationsCountLabel;

    QLabel *lowRiskLabel;
    QLabel *mediumRiskLabel;
    QLabel *highRiskLabel;

    QChartView *riskChartView;

    void setupUI();
    void loadAnalytics();
};

#endif