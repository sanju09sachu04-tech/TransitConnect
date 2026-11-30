#include "ui/JourneyPlannerPage.h"

#include <QComboBox>
#include <QDateTimeEdit>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>

JourneyPlannerPage::JourneyPlannerPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadStops();
}

void JourneyPlannerPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *heading = new QLabel("Journey Planner");
    heading->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );

    QLabel *description = new QLabel(
        "Find direct and connecting bus journeys using the timetable."
    );

    QFormLayout *formLayout = new QFormLayout();

    sourceCombo = new QComboBox();
    destinationCombo = new QComboBox();

    departureInput = new QDateTimeEdit(QDateTime::currentDateTime());
    departureInput->setCalendarPopup(true);
    departureInput->setDisplayFormat("yyyy-MM-dd HH:mm");

    formLayout->addRow("Source Stop:", sourceCombo);
    formLayout->addRow("Destination Stop:", destinationCombo);
    formLayout->addRow("Earliest Departure:", departureInput);

    QPushButton *searchButton = new QPushButton("Find Journeys");
    searchButton->setStyleSheet(
        "background-color: #2563eb; color: white;"
        "padding: 10px; font-weight: bold; border-radius: 5px;"
    );

    statusLabel = new QLabel("Select your journey details.");

    resultsTable = new QTableWidget();
    resultsTable->setColumnCount(7);

    resultsTable->setHorizontalHeaderLabels({
        "Journey Type",
        "Service(s)",
        "Transfer Stop",
        "Departure",
        "Arrival",
        "Waiting (min)",
        "Duration (min)"
    });

    resultsTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    // Alternative bus connections section
QLabel *alternativeHeading =
    new QLabel("Alternative Bus Connections");

alternativeHeading->setStyleSheet(
    "font-size: 20px; font-weight: bold; color: #172554;"
);

QLabel *alternativeDescription = new QLabel(
    "Next available buses from your transfer stop."
);

alternativesTable = new QTableWidget();
alternativesTable->setColumnCount(5);

alternativesTable->setHorizontalHeaderLabels({
    "Service Number",
    "Departure",
    "Arrival",
    "Waiting (min)",
    "Journey Duration (min)"
});

alternativesTable->horizontalHeader()->setSectionResizeMode(
    QHeaderView::Stretch
);

alternativesTable->setEditTriggers(
    QAbstractItemView::NoEditTriggers
);

alternativesTable->setSelectionBehavior(
    QAbstractItemView::SelectRows
);

    mainLayout->addWidget(heading);
    mainLayout->addWidget(description);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(searchButton);
    mainLayout->addWidget(statusLabel);
    mainLayout->addWidget(resultsTable);
    mainLayout->addWidget(alternativeHeading);
mainLayout->addWidget(alternativeDescription);
mainLayout->addWidget(alternativesTable);

    connect(searchButton, &QPushButton::clicked,
            this, &JourneyPlannerPage::searchJourneys);
}

void JourneyPlannerPage::loadStops()
{
    sourceCombo->clear();
    destinationCombo->clear();

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        statusLabel->setText("Database connection is not available.");
        return;
    }

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT stop_id, stop_name, city "
        "FROM bus_stops ORDER BY stop_name"
    )) {
        statusLabel->setText(
            "Could not load stops: " + query.lastError().text()
        );
        return;
    }

    while (query.next()) {
        int stopId = query.value(0).toInt();

        QString stopName =
            query.value(1).toString() + " - " +
            query.value(2).toString();

        sourceCombo->addItem(stopName, stopId);
        destinationCombo->addItem(stopName, stopId);
    }
    if (sourceCombo->count() > 0)
        sourceCombo->setCurrentIndex(0);
    if (destinationCombo->count() > 1)
        destinationCombo->setCurrentIndex(1);

    if (sourceCombo->count() < 2) {
        statusLabel->setText(
            "Add at least two bus stops before planning a journey."
        );
    }
}

void JourneyPlannerPage::searchJourneys()
{
    resultsTable->setRowCount(0);
    alternativesTable->setRowCount(0);

    int sourceId = sourceCombo->currentData().toInt();
    int destinationId = destinationCombo->currentData().toInt();

    if (sourceCombo->count() < 2) {
        statusLabel->setText(
            "Please add at least two bus stops first."
        );
        return;
    }

    if (sourceId == destinationId) {
        QMessageBox::warning(
            this,
            "Invalid Journey",
            "Source and destination must be different."
        );
        return;
    }

    QDateTime earliestDeparture = departureInput->dateTime();

    QList<Journey> journeys = service.findJourneys(
        sourceId,
        destinationId,
        earliestDeparture
    );

    if (!service.lastError().isEmpty()) {
        QMessageBox::critical(
            this,
            "Journey Planner Error",
            service.lastError()
        );
        return;
    }

    if (journeys.isEmpty()) {
        statusLabel->setText(
            "No journeys found. Please check the timetable records."
        );
        return;
    }

    for (const Journey &journey : journeys) {
        int row = resultsTable->rowCount();
        resultsTable->insertRow(row);

        QString type = journey.isDirect
            ? "Direct"
            : "One Transfer";

        QString services = journey.isDirect
            ? journey.firstServiceNumber
            : journey.firstServiceNumber + " + " +
              journey.connectingServiceNumber;

        QString transfer = journey.isDirect
            ? "Not Required"
            : journey.transferStop;

        QString departure =
            journey.departureTime;

        QString arrival =
            journey.arrivalTime;

        resultsTable->setItem(row, 0, new QTableWidgetItem(type));
        resultsTable->setItem(row, 1, new QTableWidgetItem(services));
        resultsTable->setItem(row, 2, new QTableWidgetItem(transfer));
        resultsTable->setItem(row, 3, new QTableWidgetItem(departure));
        resultsTable->setItem(row, 4, new QTableWidgetItem(arrival));

        resultsTable->setItem(
            row, 5,
            new QTableWidgetItem(
                QString::number(journey.waitingMinutes)
            )
        );

        resultsTable->setItem(
            row, 6,
            new QTableWidgetItem(
                QString::number(journey.totalJourneyMinutes)
            )
        );
    }

    // Search for alternative buses after the first bus arrives.
    for (const Journey &journey : journeys) {
        if (!journey.isDirect && journey.transferStopId > 0) {
            QString arrivalStr = journey.firstArrivalTime.trimmed();
            QDateTime firstArrival = QDateTime::fromString(
                arrivalStr,
                "yyyy-MM-dd HH:mm"
            );

            if (!firstArrival.isValid() && !arrivalStr.isEmpty()) {
                QTime parsedTime = QTime::fromString(arrivalStr, "HH:mm");
                if (parsedTime.isValid()) {
                    firstArrival = QDateTime(
                        earliestDeparture.date(),
                        parsedTime
                    );
                }
            }

            if (firstArrival.isValid()) {
                QDateTime alternativeSearchTime =
                    firstArrival.addSecs(5 * 60);

                showAlternativeJourneys(
                    journey.transferStopId,
                    destinationId,
                    alternativeSearchTime
                );
            }

            break;
        }
    }

    statusLabel->setText(
        QString::number(journeys.size()) +
        " journey option(s) found."
    );
}
void JourneyPlannerPage::showAlternativeJourneys(
    int transferStopId,
    int destinationStopId,
    const QDateTime &afterTime)
{
    alternativesTable->setRowCount(0);

    QList<Journey> alternatives =
        service.findAlternativeJourneys(
            transferStopId,
            destinationStopId,
            afterTime
        );

    if (!service.lastError().isEmpty()) {
        statusLabel->setText(
            "Alternative search error: " + service.lastError()
        );
        return;
    }

    for (const Journey &journey : alternatives) {
        int row = alternativesTable->rowCount();
        alternativesTable->insertRow(row);

        alternativesTable->setItem(
            row, 0,
            new QTableWidgetItem(journey.connectingServiceNumber)
        );

        alternativesTable->setItem(
            row, 1,
            new QTableWidgetItem(journey.departureTime)
        );

        alternativesTable->setItem(
            row, 2,
            new QTableWidgetItem(journey.arrivalTime)
        );

        alternativesTable->setItem(
            row, 3,
            new QTableWidgetItem(
                QString::number(journey.waitingMinutes)
            )
        );

        alternativesTable->setItem(
            row, 4,
            new QTableWidgetItem(
                QString::number(journey.totalJourneyMinutes)
            )
        );
    }
}