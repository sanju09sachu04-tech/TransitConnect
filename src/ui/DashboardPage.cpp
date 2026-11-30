#include "ui/DashboardPage.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QPainter>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QTableWidget>
#include <QHeaderView>
#include <QAbstractItemView>
DashboardPage::DashboardPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadDashboardData();
}

void DashboardPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *heading = new QLabel("Welcome to TransitConnect");
    heading->setStyleSheet(
        "font-size: 26px; font-weight: bold; color: #172554;"
    );

    QLabel *subtitle = new QLabel(
        "Public Transport Missed-Connection Risk Simulator"
    );

    subtitle->setStyleSheet("font-size: 14px; color: #64748b;");

    QGridLayout *statsLayout = new QGridLayout();

    stopsValue = new QLabel("0");
    routesValue = new QLabel("0");
    tripsValue = new QLabel("0");
    simulationsValue = new QLabel("0");

    lowRiskValue = new QLabel("0");
    mediumRiskValue = new QLabel("0");
    highRiskValue = new QLabel("0");

    auto createCard = [](const QString &title, QLabel *value) {
        QGroupBox *card = new QGroupBox(title);
        QVBoxLayout *layout = new QVBoxLayout(card);

        value->setStyleSheet(
            "font-size: 28px; font-weight: bold; color: #2563eb;"
        );

        layout->addWidget(value);
        card->setMinimumHeight(85);

        return card;
    };

    statsLayout->addWidget(
        createCard("Total Bus Stops", stopsValue), 0, 0
    );

    statsLayout->addWidget(
        createCard("Total Routes", routesValue), 0, 1
    );

    statsLayout->addWidget(
        createCard("Scheduled Trips", tripsValue), 0, 2
    );

    statsLayout->addWidget(
        createCard("Total Simulations", simulationsValue), 0, 3
    );

    statsLayout->addWidget(
        createCard("Low Risk", lowRiskValue), 1, 0
    );

    statsLayout->addWidget(
        createCard("Medium Risk", mediumRiskValue), 1, 1
    );

    statsLayout->addWidget(
        createCard("High Risk", highRiskValue), 1, 2
    );

    QGroupBox *chartBox =
        new QGroupBox("Connection Risk Overview");

    QVBoxLayout *chartLayout = new QVBoxLayout(chartBox);

    riskChartView = new QChartView();
    riskChartView->setMinimumHeight(300);
    riskChartView->setRenderHint(QPainter::Antialiasing);

    chartLayout->addWidget(riskChartView);
    // Recent Simulation Activity
QGroupBox *recentBox =
    new QGroupBox("Recent Simulation Activity");

QVBoxLayout *recentLayout =
    new QVBoxLayout(recentBox);

recentSimulationsTable = new QTableWidget();
recentSimulationsTable->setColumnCount(6);

recentSimulationsTable->setHorizontalHeaderLabels({
    "Date & Time",
    "First Bus",
    "Connecting Bus",
    "Delay",
    "Remaining",
    "Risk"
});

recentSimulationsTable->setEditTriggers(
    QAbstractItemView::NoEditTriggers
);

recentSimulationsTable->setSelectionBehavior(
    QAbstractItemView::SelectRows
);

recentSimulationsTable->horizontalHeader()->setSectionResizeMode(
    QHeaderView::Stretch
);

recentSimulationsTable->setMinimumHeight(180);

recentLayout->addWidget(recentSimulationsTable);

    QPushButton *refreshButton =
        new QPushButton("Refresh Dashboard");

    refreshButton->setStyleSheet(
        "background-color: #2563eb; color: white;"
        "padding: 10px; font-weight: bold; border-radius: 5px;"
    );

    connect(refreshButton, &QPushButton::clicked,
            this, &DashboardPage::loadDashboardData);

    mainLayout->addWidget(heading);
    mainLayout->addWidget(subtitle);
    mainLayout->addLayout(statsLayout);
    mainLayout->addWidget(chartBox);
mainLayout->addWidget(recentBox);
mainLayout->addWidget(refreshButton);
    mainLayout->addStretch();
}

void DashboardPage::loadDashboardData()
{
    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        QMessageBox::critical(
            this,
            "Database Error",
            "Database connection is not available."
        );
        return;
    }

    auto getCount = [&](const QString &sql, int &value) {
        QSqlQuery query(db);

        if (!query.exec(sql) || !query.next()) {
            QMessageBox::critical(
                this,
                "Dashboard Error",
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

    int low = 0;
    int medium = 0;
    int high = 0;

    if (!getCount("SELECT COUNT(*) FROM bus_stops", stops) ||
        !getCount("SELECT COUNT(*) FROM bus_routes", routes) ||
        !getCount("SELECT COUNT(*) FROM bus_trips", trips) ||
        !getCount("SELECT COUNT(*) FROM simulations", simulations) ||
        !getCount(
            "SELECT COUNT(*) FROM simulations "
            "WHERE risk_category = 'Low'", low) ||
        !getCount(
            "SELECT COUNT(*) FROM simulations "
            "WHERE risk_category = 'Medium'", medium) ||
        !getCount(
            "SELECT COUNT(*) FROM simulations "
            "WHERE risk_category = 'High'", high)) {
        return;
    }

    stopsValue->setText(QString::number(stops));
    routesValue->setText(QString::number(routes));
    tripsValue->setText(QString::number(trips));
    simulationsValue->setText(QString::number(simulations));

    lowRiskValue->setText(QString::number(low));
    mediumRiskValue->setText(QString::number(medium));
    highRiskValue->setText(QString::number(high));

    QPieSeries *series = new QPieSeries();

    if (low > 0)
        series->append("Low Risk", low);

    if (medium > 0)
        series->append("Medium Risk", medium);

    if (high > 0)
        series->append("High Risk", high);

    if (series->count() == 0)
        series->append("No Simulations Yet", 1);

    for (QPieSlice *slice : series->slices()) {
        slice->setLabel(
            slice->label() + " (" +
            QString::number(slice->value()) + ")"
        );

        slice->setLabelVisible(true);
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Simulation Risk Distribution");
    chart->legend()->setAlignment(Qt::AlignBottom);

    riskChartView->setChart(chart);
     // Load the latest five simulation records
    recentSimulationsTable->setRowCount(0);

    QSqlQuery recentQuery(db);

    recentQuery.prepare(
    "SELECT s.analysis_datetime, "
    "t1.service_number, "
    "t2.service_number, "
    "s.expected_delay, "
    "s.remaining_minutes, "
    "s.risk_category "
    "FROM simulations s "
    "LEFT JOIN bus_trips t1 "
    "ON s.first_trip_id = t1.trip_id "
    "LEFT JOIN bus_trips t2 "
    "ON s.connecting_trip_id = t2.trip_id "
    "ORDER BY s.simulation_id DESC "
    "LIMIT 5"
);

    if (!recentQuery.exec()) {
        QMessageBox::warning(
            this,
            "Dashboard Error",
            recentQuery.lastError().text()
        );
        return;
    }

    while (recentQuery.next())
    {
        int row = recentSimulationsTable->rowCount();

        recentSimulationsTable->insertRow(row);

        for (int column = 0; column < 6; column++)
        {
            QString value =
                recentQuery.value(column).toString();

            if ((column == 1 || column == 2) &&
    recentQuery.value(column).isNull())
{
    value = "N/A";
}
            if (column == 3 || column == 4)
            {
                value += " min";
            }

            recentSimulationsTable->setItem(
                row,
                column,
                new QTableWidgetItem(value)
            );
        }
    }
}