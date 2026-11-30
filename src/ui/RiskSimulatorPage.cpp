#include "ui/RiskSimulatorPage.h"

#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QGroupBox>

RiskSimulatorPage::RiskSimulatorPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadTrips();
}

void RiskSimulatorPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *heading = new QLabel("Connection Risk Simulator");
    heading->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );

    QLabel *description = new QLabel(
        "Simulate bus delays and analyze the risk of missing a connecting bus."
    );
    description->setWordWrap(true);

    QFormLayout *formLayout = new QFormLayout();

    firstTripCombo = new QComboBox();
    connectingTripCombo = new QComboBox();

    expectedDelayInput = new QSpinBox();
    expectedDelayInput->setRange(0, 300);
    expectedDelayInput->setSuffix(" minutes");

    transferBufferInput = new QSpinBox();
    transferBufferInput->setRange(0, 120);
    transferBufferInput->setValue(5);
    transferBufferInput->setSuffix(" minutes");

    formLayout->addRow("First Bus:", firstTripCombo);
    formLayout->addRow("Connecting Bus:", connectingTripCombo);
    formLayout->addRow("Expected Delay:", expectedDelayInput);
    formLayout->addRow("Transfer Buffer:", transferBufferInput);

    QPushButton *calculateButton =
        new QPushButton("Calculate Connection Risk");
    calculateButton->setObjectName("calculateRiskButton");

    calculateButton->setStyleSheet(
        "background-color: #2563eb; color: white;"
        "padding: 10px; font-weight: bold; border-radius: 5px;"
    );

    QGroupBox *resultBox = new QGroupBox("Risk Analysis Result");
    QVBoxLayout *resultLayout = new QVBoxLayout(resultBox);

    availableTimeLabel = new QLabel("Available Time: --");
    remainingTimeLabel = new QLabel("Remaining Time: --");
    riskCategoryLabel = new QLabel("Risk Category: Not Calculated");
    recommendationLabel = new QLabel("Recommendation: --");
    recommendationLabel->setWordWrap(true);

    resultLayout->addWidget(availableTimeLabel);
    resultLayout->addWidget(remainingTimeLabel);
    resultLayout->addWidget(riskCategoryLabel);
    resultLayout->addWidget(recommendationLabel);

    mainLayout->addWidget(heading);
    mainLayout->addWidget(description);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(calculateButton);
    mainLayout->addWidget(resultBox);
    mainLayout->addStretch();

    auto updateConnectingTrips = [this, calculateButton]() {
        connectingTripCombo->clear();

        if (firstTripCombo->count() == 0) {
            calculateButton->setEnabled(false);
            return;
        }

        int firstTripId = firstTripCombo->currentData().toInt();
        int firstDestStopId =
            firstTripCombo->currentData(Qt::UserRole + 1).toInt();

        QSqlDatabase db =
            QSqlDatabase::database("TransitConnectConnection");

        if (!db.isOpen()) {
            calculateButton->setEnabled(false);
            return;
        }

        QSqlQuery query(db);
        query.prepare(
            "SELECT t.trip_id, t.service_number, "
            "s1.stop_name, s2.stop_name, "
            "t.departure_datetime "
            "FROM bus_trips t "
            "JOIN bus_stops s1 ON t.departure_stop_id = s1.stop_id "
            "JOIN bus_stops s2 ON t.destination_stop_id = s2.stop_id "
            "WHERE t.trip_id != :firstId "
            "AND t.departure_stop_id = :destStopId "
            "ORDER BY t.departure_datetime"
        );
        query.bindValue(":firstId", firstTripId);
        query.bindValue(":destStopId", firstDestStopId);

        if (!query.exec()) {
            calculateButton->setEnabled(false);
            return;
        }

        while (query.next()) {
            int tripId = query.value(0).toInt();
            QString service = query.value(1).toString();
            QString source = query.value(2).toString();
            QString destination = query.value(3).toString();
            QString departure = query.value(4).toString();

            QString displayText =
                service + " | " + source + " to " + destination +
                " | " + departure;

            connectingTripCombo->addItem(displayText, tripId);
        }

        if (connectingTripCombo->count() == 0) {
            connectingTripCombo->addItem(
                "No connecting buses from arrival stop", -1
            );
            calculateButton->setEnabled(false);
        } else {
            calculateButton->setEnabled(true);
        }
    };

    connect(firstTripCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            [updateConnectingTrips](int) {
                updateConnectingTrips();
            });

    connect(calculateButton, &QPushButton::clicked,
            this, &RiskSimulatorPage::calculateRisk);
}

void RiskSimulatorPage::loadTrips()
{
    firstTripCombo->blockSignals(true);
    firstTripCombo->clear();
    connectingTripCombo->clear();

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        firstTripCombo->blockSignals(false);
        QMessageBox::critical(
            this, "Database Error",
            "Database connection is not available."
        );
        return;
    }

    QSqlQuery settingsQuery(db);
    if (settingsQuery.exec(
        "SELECT setting_value FROM app_settings "
        "WHERE setting_key = 'transfer_buffer'"
    )) {
        if (settingsQuery.next()) {
            transferBufferInput->setValue(
                settingsQuery.value(0).toInt()
            );
        }
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT t.trip_id, t.service_number, "
        "s1.stop_name, s2.stop_name, "
        "t.departure_datetime, t.destination_stop_id "
        "FROM bus_trips t "
        "JOIN bus_stops s1 ON t.departure_stop_id = s1.stop_id "
        "JOIN bus_stops s2 ON t.destination_stop_id = s2.stop_id "
        "ORDER BY t.departure_datetime"
    );

    if (!query.exec()) {
        firstTripCombo->blockSignals(false);
        QMessageBox::critical(
            this, "Database Error",
            query.lastError().text()
        );
        return;
    }

    while (query.next()) {
        int tripId = query.value(0).toInt();
        QString service = query.value(1).toString();
        QString source = query.value(2).toString();
        QString destination = query.value(3).toString();
        QString departure = query.value(4).toString();
        int destStopId = query.value(5).toInt();

        QString displayText =
            service + " | " + source + " to " + destination +
            " | " + departure;

        int idx = firstTripCombo->count();
        firstTripCombo->addItem(displayText, tripId);
        firstTripCombo->setItemData(idx, destStopId, Qt::UserRole + 1);
    }

    firstTripCombo->blockSignals(false);

    if (firstTripCombo->count() == 0) {
        connectingTripCombo->addItem("No trips available", -1);
        availableTimeLabel->setText(
            "No timetable trips available. Add trips first."
        );
        return;
    }

    firstTripCombo->setCurrentIndex(0);
    emit firstTripCombo->currentIndexChanged(0);
}

void RiskSimulatorPage::calculateRisk()
{
    if (firstTripCombo->count() == 0) {
        QMessageBox::warning(
            this, "No Trips",
            "Please add timetable trips before running the simulator."
        );
        return;
    }

    int firstTripId = firstTripCombo->currentData().toInt();
    int connectingTripId = connectingTripCombo->currentData().toInt();

    if (connectingTripId <= 0 || firstTripId == connectingTripId) {
        QMessageBox::warning(
            this, "Invalid Selection",
            "Please select a valid connecting bus trip."
        );
        return;
    }

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    QSqlQuery query(db);
    query.prepare(
        "SELECT t1.destination_stop_id, "
        "t2.departure_stop_id, "
        "t1.arrival_datetime, "
        "t2.departure_datetime "
        "FROM bus_trips t1, bus_trips t2 "
        "WHERE t1.trip_id = :firstId "
        "AND t2.trip_id = :secondId"
    );

    query.bindValue(":firstId", firstTripId);
    query.bindValue(":secondId", connectingTripId);

    if (!query.exec() || !query.next()) {
        QMessageBox::critical(
            this, "Database Error",
            query.lastError().text()
        );
        return;
    }

    int transferStopId = query.value(0).toInt();
    int connectingDepartureStopId = query.value(1).toInt();

    if (transferStopId != connectingDepartureStopId) {
        QMessageBox::warning(
            this, "Invalid Connection",
            "The first bus does not arrive at the departure stop "
            "of the connecting bus."
        );
        return;
    }

    QDateTime firstArrival = QDateTime::fromString(
        query.value(2).toString(), "yyyy-MM-dd HH:mm"
    );

    QDateTime connectingDeparture = QDateTime::fromString(
        query.value(3).toString(), "yyyy-MM-dd HH:mm"
    );

    if (!firstArrival.isValid() ||
        !connectingDeparture.isValid()) {
        QMessageBox::critical(
            this, "Date Error",
            "Could not read the timetable date and time."
        );
        return;
    }

    int availableMinutes =
        firstArrival.secsTo(connectingDeparture) / 60;

    if (availableMinutes < 0) {
        QMessageBox::warning(
            this, "Invalid Timetable",
            "The connecting bus departs before the first bus arrives."
        );
        return;
    }

    int expectedDelay = expectedDelayInput->value();
    int transferBuffer = transferBufferInput->value();

    RiskResult result = riskService.analyzeRisk(
        availableMinutes,
        expectedDelay,
        transferBuffer
    );

    availableTimeLabel->setText(
        "Available Time: " +
        QString::number(result.availableMinutes) + " minutes"
    );

    remainingTimeLabel->setText(
        "Remaining Time: " +
        QString::number(result.remainingMinutes) + " minutes"
    );

    riskCategoryLabel->setText(
        "Risk Category: " + result.riskCategory
    );

    recommendationLabel->setText(
        "Recommendation: " + result.recommendation
    );

    SimulationRecord record;
    record.firstTripId = firstTripId;
    record.connectingTripId = connectingTripId;
    record.expectedDelay = expectedDelay;
    record.transferBuffer = transferBuffer;
    record.availableMinutes = result.availableMinutes;
    record.remainingMinutes = result.remainingMinutes;
    record.riskCategory = result.riskCategory;
    record.recommendation = result.recommendation;

    if (!simulationRepository.addSimulation(record)) {
        QMessageBox::warning(
            this,
            "Save Error",
            "Risk calculated, but history could not be saved:\n" +
            simulationRepository.lastError()
        );
    }

    if (result.riskCategory == "High") {
        riskCategoryLabel->setStyleSheet(
            "color: #dc2626; font-size: 18px; font-weight: bold;"
        );
    }
    else if (result.riskCategory == "Medium") {
        riskCategoryLabel->setStyleSheet(
            "color: #d97706; font-size: 18px; font-weight: bold;"
        );
    }
    else {
        riskCategoryLabel->setStyleSheet(
            "color: #16a34a; font-size: 18px; font-weight: bold;"
        );
    }
}