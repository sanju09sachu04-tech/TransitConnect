#include "ui/AnalyticsPage.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QMap>
#include <QColor>
#include <QPainter>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>

namespace {
struct RouteRiskStats {
    int low = 0;
    int medium = 0;
    int high = 0;
};

struct StopHotspotStats {
    QString stopName;
    int simulations = 0;
    double totalDelay = 0.0;
    double totalRemaining = 0.0;
    int highRiskCount = 0;
};
} // namespace

AnalyticsPage::AnalyticsPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadAnalytics();
}

void AnalyticsPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *heading = new QLabel("Analytics Dashboard");
    heading->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );

    QLabel *description = new QLabel(
        "Analyze risk distribution, route vulnerability, and transfer-stop bottlenecks."
    );

    QGridLayout *statsLayout = new QGridLayout();

    stopsCountLabel = new QLabel("0");
    routesCountLabel = new QLabel("0");
    tripsCountLabel = new QLabel("0");
    simulationsCountLabel = new QLabel("0");

    lowRiskLabel = new QLabel("0");
    mediumRiskLabel = new QLabel("0");
    highRiskLabel = new QLabel("0");

    auto createCard = [](const QString &title, QLabel *value) {
        QGroupBox *card = new QGroupBox(title);
        QVBoxLayout *layout = new QVBoxLayout(card);

        value->setStyleSheet(
            "font-size: 24px; font-weight: bold; color: #2563eb;"
        );

        layout->addWidget(value);
        return card;
    };

    statsLayout->addWidget(createCard("Total Bus Stops", stopsCountLabel), 0, 0);
    statsLayout->addWidget(createCard("Total Routes", routesCountLabel), 0, 1);
    statsLayout->addWidget(createCard("Total Timetable Trips", tripsCountLabel), 0, 2);
    statsLayout->addWidget(createCard("Total Simulations", simulationsCountLabel), 0, 3);

    statsLayout->addWidget(createCard("Low Risk", lowRiskLabel), 1, 0);
    statsLayout->addWidget(createCard("Medium Risk", mediumRiskLabel), 1, 1);
    statsLayout->addWidget(createCard("High Risk", highRiskLabel), 1, 2);

    QHBoxLayout *chartsRow = new QHBoxLayout();

    QGroupBox *pieBox = new QGroupBox("Overall Risk Distribution");
    QVBoxLayout *pieLayout = new QVBoxLayout(pieBox);
    riskChartView = new QChartView();
    riskChartView->setObjectName("riskPieChartView");
    riskChartView->setMinimumHeight(260);
    riskChartView->setRenderHint(QPainter::Antialiasing);
    pieLayout->addWidget(riskChartView);

    QGroupBox *barBox = new QGroupBox("Risk Breakdown by Route");
    QVBoxLayout *barLayout = new QVBoxLayout(barBox);
    QChartView *routeBarView = new QChartView();
    routeBarView->setObjectName("routeBarChartView");
    routeBarView->setMinimumHeight(260);
    routeBarView->setRenderHint(QPainter::Antialiasing);
    barLayout->addWidget(routeBarView);

    chartsRow->addWidget(pieBox, 1);
    chartsRow->addWidget(barBox, 1);

    QGroupBox *hotspotBox = new QGroupBox("Transfer Stop Risk Summary");
    QVBoxLayout *hotspotLayout = new QVBoxLayout(hotspotBox);

    QTableWidget *hotspotTbl = new QTableWidget();
    hotspotTbl->setObjectName("transferHotspotTable");
    hotspotTbl->setColumnCount(5);
    hotspotTbl->setHorizontalHeaderLabels({
        "Transfer Stop",
        "Simulations",
        "Avg Delay (min)",
        "Avg Remaining (min)",
        "High Risk (%)"
    });
    hotspotTbl->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    hotspotTbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    hotspotTbl->setSelectionBehavior(QAbstractItemView::SelectRows);
    hotspotTbl->setMinimumHeight(150);

    hotspotLayout->addWidget(hotspotTbl);

    QPushButton *refreshButton =
        new QPushButton("Refresh Analytics");

    refreshButton->setStyleSheet(
        "background-color: #2563eb; color: white;"
        "padding: 10px; font-weight: bold; border-radius: 5px;"
    );

    connect(refreshButton, &QPushButton::clicked,
            this, &AnalyticsPage::loadAnalytics);

    mainLayout->addWidget(heading);
    mainLayout->addWidget(description);
    mainLayout->addLayout(statsLayout);
    mainLayout->addLayout(chartsRow);
    mainLayout->addWidget(hotspotBox);
    mainLayout->addWidget(refreshButton);
}

void AnalyticsPage::loadAnalytics()
{
    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        QMessageBox::critical(
            this, "Database Error",
            "Database connection is not available."
        );
        return;
    }

    auto getCount = [&](const QString &sql, int &value) {
        QSqlQuery query(db);

        if (!query.exec(sql) || !query.next()) {
            QMessageBox::critical(
                this, "Analytics Error",
                query.lastError().text()
            );
            return false;
        }

        value = query.value(0).toInt();
        return true;
    };

    int stops = 0;
    int routes = 0;
    int trips = 0;
    int simulations = 0;

    if (!getCount("SELECT COUNT(*) FROM bus_stops", stops) ||
        !getCount("SELECT COUNT(*) FROM bus_routes", routes) ||
        !getCount("SELECT COUNT(*) FROM bus_trips", trips) ||
        !getCount("SELECT COUNT(*) FROM simulations", simulations)) {
        return;
    }

    int low = 0;
    int medium = 0;
    int high = 0;

    if (!getCount(
            "SELECT COUNT(*) FROM simulations WHERE risk_category='Low'",
            low
        ) ||
        !getCount(
            "SELECT COUNT(*) FROM simulations WHERE risk_category='Medium'",
            medium
        ) ||
        !getCount(
            "SELECT COUNT(*) FROM simulations WHERE risk_category='High'",
            high
        )) {
        return;
    }

    stopsCountLabel->setText(QString::number(stops));
    routesCountLabel->setText(QString::number(routes));
    tripsCountLabel->setText(QString::number(trips));
    simulationsCountLabel->setText(QString::number(simulations));

    lowRiskLabel->setText(QString::number(low));
    mediumRiskLabel->setText(QString::number(medium));
    highRiskLabel->setText(QString::number(high));

    // 1. Overall Risk Pie Chart
    QPieSeries *pieSeries = new QPieSeries();

    if (low > 0)
        pieSeries->append("Low Risk", low);
    if (medium > 0)
        pieSeries->append("Medium Risk", medium);
    if (high > 0)
        pieSeries->append("High Risk", high);
    if (pieSeries->count() == 0)
        pieSeries->append("No simulations yet", 1);

    for (QPieSlice *slice : pieSeries->slices()) {
        slice->setLabel(
            slice->label() + " (" +
            QString::number(slice->value()) + ")"
        );
        slice->setLabelVisible(true);
    }

    QChart *pieChart = new QChart();
    pieChart->addSeries(pieSeries);
    pieChart->setTitle("Risk Category Distribution");
    pieChart->legend()->setAlignment(Qt::AlignBottom);
    riskChartView->setChart(pieChart);

    // 2. Route Risk Breakdown & Transfer Stop Aggregation
    QMap<QString, RouteRiskStats> routeStatsMap;
    QMap<int, StopHotspotStats> stopStatsMap;

    QSqlQuery simQuery(db);
    simQuery.prepare(
        "SELECT s.risk_category, s.expected_delay, s.remaining_minutes, "
        "r.route_code, t1.destination_stop_id, st.stop_name "
        "FROM simulations s "
        "LEFT JOIN bus_trips t1 ON s.first_trip_id = t1.trip_id "
        "LEFT JOIN bus_routes r ON t1.route_id = r.route_id "
        "LEFT JOIN bus_stops st ON t1.destination_stop_id = st.stop_id"
    );

    int maxBarValue = 1;
    if (simQuery.exec()) {
        while (simQuery.next()) {
            QString category = simQuery.value(0).toString();
            double delay = simQuery.value(1).toDouble();
            double remaining = simQuery.value(2).toDouble();
            QString routeCode = simQuery.value(3).toString().trimmed();
            if (routeCode.isEmpty())
                routeCode = "Unassigned";

            int stopId = simQuery.value(4).toInt();
            QString stopName = simQuery.value(5).toString().trimmed();
            if (stopName.isEmpty())
                stopName = "Unknown Stop";

            RouteRiskStats &rStats = routeStatsMap[routeCode];
            if (category == "Low")
                rStats.low++;
            else if (category == "Medium")
                rStats.medium++;
            else if (category == "High")
                rStats.high++;

            maxBarValue = qMax(
                maxBarValue,
                qMax(rStats.low, qMax(rStats.medium, rStats.high))
            );

            StopHotspotStats &sStats = stopStatsMap[stopId];
            sStats.stopName = stopName;
            sStats.simulations++;
            sStats.totalDelay += delay;
            sStats.totalRemaining += remaining;
            if (category == "High")
                sStats.highRiskCount++;
        }
    }

    QBarSet *lowSet = new QBarSet("Low");
    QBarSet *medSet = new QBarSet("Medium");
    QBarSet *highSet = new QBarSet("High");

    lowSet->setColor(QColor("#16a34a"));
    medSet->setColor(QColor("#d97706"));
    highSet->setColor(QColor("#dc2626"));

    QStringList routeCategories;
    for (auto it = routeStatsMap.begin(); it != routeStatsMap.end(); ++it) {
        routeCategories << it.key();
        *lowSet << it.value().low;
        *medSet << it.value().medium;
        *highSet << it.value().high;
    }

    if (routeCategories.isEmpty()) {
        routeCategories << "No Data";
        *lowSet << 0;
        *medSet << 0;
        *highSet << 0;
    }

    QBarSeries *barSeries = new QBarSeries();
    barSeries->append(lowSet);
    barSeries->append(medSet);
    barSeries->append(highSet);

    QChart *barChart = new QChart();
    barChart->addSeries(barSeries);
    barChart->setTitle("Simulations by Route & Risk");
    barChart->setAnimationOptions(QChart::SeriesAnimations);
    barChart->legend()->setAlignment(Qt::AlignBottom);

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(routeCategories);
    barChart->addAxis(axisX, Qt::AlignBottom);
    barSeries->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setRange(0, qMax(1, maxBarValue));
    axisY->setTickCount(qMin(qMax(2, maxBarValue + 1), 7));
    axisY->setLabelFormat("%d");
    barChart->addAxis(axisY, Qt::AlignLeft);
    barSeries->attachAxis(axisY);

    QChartView *routeBarView = findChild<QChartView *>("routeBarChartView");
    if (routeBarView) {
        routeBarView->setChart(barChart);
    
    }

    // 3. Populate Transfer Stop Risk Table
    QTableWidget *hotspotTbl = findChild<QTableWidget *>("transferHotspotTable");
    if (hotspotTbl) {
        hotspotTbl->setRowCount(0);
        for (auto it = stopStatsMap.begin(); it != stopStatsMap.end(); ++it) {
            const StopHotspotStats &s = it.value();
            int row = hotspotTbl->rowCount();
            hotspotTbl->insertRow(row);

            double avgDelay = s.simulations > 0 ? s.totalDelay / s.simulations : 0.0;
            double avgRemaining = s.simulations > 0 ? s.totalRemaining / s.simulations : 0.0;
            double highPct = s.simulations > 0
                ? (static_cast<double>(s.highRiskCount) * 100.0) / s.simulations
                : 0.0;

            hotspotTbl->setItem(row, 0, new QTableWidgetItem(s.stopName));
            hotspotTbl->setItem(row, 1, new QTableWidgetItem(QString::number(s.simulations)));
            hotspotTbl->setItem(row, 2, new QTableWidgetItem(QString::number(avgDelay, 'f', 1)));
            hotspotTbl->setItem(row, 3, new QTableWidgetItem(QString::number(avgRemaining, 'f', 1)));
            hotspotTbl->setItem(row, 4, new QTableWidgetItem(QString::number(highPct, 'f', 1) + "%"));
        }
    }
}