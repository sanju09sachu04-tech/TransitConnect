
#include "ui/BusTripsPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QAbstractItemView>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QFileDialog>
#include <QFile>

BusTripsPage::BusTripsPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadRoutes();
    loadStops();
    loadTrips();
}

void BusTripsPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Timetable Management");
    title->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );
    mainLayout->addWidget(title);

    QFormLayout *form = new QFormLayout();

    serviceInput = new QLineEdit();
    serviceInput->setPlaceholderText("Example: BUS101");

    routeCombo = new QComboBox();
    departureCombo = new QComboBox();
    destinationCombo = new QComboBox();

    departureTimeInput = new QDateTimeEdit(QDateTime::currentDateTime());
    departureTimeInput->setCalendarPopup(true);
    departureTimeInput->setDisplayFormat("yyyy-MM-dd HH:mm");

    arrivalTimeInput = new QDateTimeEdit(
        QDateTime::currentDateTime().addSecs(3600)
    );
    arrivalTimeInput->setCalendarPopup(true);
    arrivalTimeInput->setDisplayFormat("yyyy-MM-dd HH:mm");

    operatingDaysCombo = new QComboBox();
    operatingDaysCombo->addItems({
        "Daily",
        "Weekdays",
        "Weekends",
        "Monday",
        "Tuesday",
        "Wednesday",
        "Thursday",
        "Friday",
        "Saturday",
        "Sunday"
    });

    descriptionInput = new QLineEdit();
    descriptionInput->setPlaceholderText("Optional description");

    form->addRow("Service Number:", serviceInput);
    form->addRow("Bus Route:", routeCombo);
    form->addRow("Departure Stop:", departureCombo);
    form->addRow("Destination Stop:", destinationCombo);
    form->addRow("Departure Date & Time:", departureTimeInput);
    form->addRow("Arrival Date & Time:", arrivalTimeInput);
    form->addRow("Operating Days:", operatingDaysCombo);
    form->addRow("Description:", descriptionInput);

    mainLayout->addLayout(form);

    QHBoxLayout *buttonLayout = new QHBoxLayout();

    QPushButton *addButton = new QPushButton("Add Trip");
    QPushButton *updateButton = new QPushButton("Update Trip");
    QPushButton *deleteButton = new QPushButton("Delete Trip");
    QPushButton *clearButton = new QPushButton("Clear");
    QPushButton *exportButton = new QPushButton("Export CSV");

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(updateButton);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addWidget(clearButton);
    buttonLayout->addWidget(exportButton);

    mainLayout->addLayout(buttonLayout);

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText(
        "Search by service number or description"
    );
    mainLayout->addWidget(searchInput);

    tripsTable = new QTableWidget();
    tripsTable->setColumnCount(8);

    tripsTable->setHorizontalHeaderLabels({
        "ID",
        "Service Number",
        "Route ID",
        "Departure Stop",
        "Destination Stop",
        "Departure",
        "Arrival",
        "Operating Days"
    });

    tripsTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    tripsTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    tripsTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    tripsTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    mainLayout->addWidget(tripsTable);

    connect(addButton, &QPushButton::clicked,
            this, [this]() { addTrip(); });

    connect(updateButton, &QPushButton::clicked,
            this, [this]() { updateTrip(); });

    connect(deleteButton, &QPushButton::clicked,
            this, [this]() { deleteTrip(); });

    connect(clearButton, &QPushButton::clicked,
            this, [this]() { clearForm(); });
    
    connect(exportButton, &QPushButton::clicked,
        this, &BusTripsPage::exportTripsCSV);

    connect(searchInput, &QLineEdit::textChanged,
            this, [this]() { searchTrips(); });

    connect(tripsTable, &QTableWidget::cellClicked,
            this, [this](int row, int) {
        if (!tripsTable->item(row, 0))
            return;

        QTableWidgetItem *serviceItem = tripsTable->item(row, 1);
serviceInput->setText(
    serviceItem ? serviceItem->text() : QString()
);
descriptionInput->setText(
    serviceItem ? serviceItem->data(Qt::UserRole).toString() : QString()
);

        routeCombo->setCurrentIndex(
            routeCombo->findData(
                tripsTable->item(row, 2)->data(Qt::UserRole)
            )
        );

        departureCombo->setCurrentIndex(
            departureCombo->findData(
                tripsTable->item(row, 3)->data(Qt::UserRole)
            )
        );

        destinationCombo->setCurrentIndex(
            destinationCombo->findData(
                tripsTable->item(row, 4)->data(Qt::UserRole)
            )
        );

        departureTimeInput->setDateTime(
            QDateTime::fromString(
                tripsTable->item(row, 5)->text(),
                "yyyy-MM-dd HH:mm"
            )
        );

        arrivalTimeInput->setDateTime(
            QDateTime::fromString(
                tripsTable->item(row, 6)->text(),
                "yyyy-MM-dd HH:mm"
            )
        );

        operatingDaysCombo->setCurrentText(
            tripsTable->item(row, 7)->text()
        );
    });
}

void BusTripsPage::loadRoutes()
{
    routeCombo->clear();

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT route_id, route_code, route_name "
        "FROM bus_routes WHERE is_active = 1 "
        "ORDER BY route_code"
    )) {
        QMessageBox::critical(
            this, "Database Error", query.lastError().text()
        );
        return;
    }

    while (query.next()) {
        QString label =
            query.value(1).toString() + " - " +
            query.value(2).toString();

        routeCombo->addItem(label, query.value(0));
    }
}

void BusTripsPage::loadStops()
{
    departureCombo->clear();
    destinationCombo->clear();
    if (departureCombo->count() > 0)
    departureCombo->setCurrentIndex(0);
if (destinationCombo->count() > 1)
    destinationCombo->setCurrentIndex(1);

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT stop_id, stop_name, city "
        "FROM bus_stops ORDER BY city, stop_name"
    )) {
        QMessageBox::critical(
            this, "Database Error", query.lastError().text()
        );
        return;
    }

    while (query.next()) {
        QString label =
            query.value(1).toString() + " - " +
            query.value(2).toString();

        departureCombo->addItem(label, query.value(0));
        destinationCombo->addItem(label, query.value(0));
    }
    while (query.next()) {
        QString label =
            query.value(1).toString() + " - " +
            query.value(2).toString();

        departureCombo->addItem(label, query.value(0));
        destinationCombo->addItem(label, query.value(0));
    }

    if (departureCombo->count() > 0)
        departureCombo->setCurrentIndex(0);
    if (destinationCombo->count() > 1)
        destinationCombo->setCurrentIndex(1);
}

void BusTripsPage::loadTrips()
{
    tripsTable->setRowCount(0);

    QList<BusTrip> trips = repository.getAllTrips();

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    for (const BusTrip &trip : trips) {
        int row = tripsTable->rowCount();
        tripsTable->insertRow(row);

        QSqlQuery routeQuery(db);
        routeQuery.prepare(
            "SELECT route_code FROM bus_routes "
            "WHERE route_id = :id"
        );
        routeQuery.bindValue(":id", trip.routeId);

        QString routeCode;

        if (routeQuery.exec() && routeQuery.next())
            routeCode = routeQuery.value(0).toString();

        auto getStopName = [&db](int stopId) {
            QSqlQuery query(db);
            query.prepare(
                "SELECT stop_name FROM bus_stops "
                "WHERE stop_id = :id"
            );
            query.bindValue(":id", stopId);

            if (query.exec() && query.next())
                return query.value(0).toString();

            return QString("Unknown");
        };

        tripsTable->setItem(row, 0,
            new QTableWidgetItem(QString::number(trip.tripId)));

        QTableWidgetItem *serviceItem =
    new QTableWidgetItem(trip.serviceNumber);
serviceItem->setData(Qt::UserRole, trip.description);
tripsTable->setItem(row, 1, serviceItem);

        QTableWidgetItem *routeItem =
            new QTableWidgetItem(routeCode);
        routeItem->setData(Qt::UserRole, trip.routeId);
        tripsTable->setItem(row, 2, routeItem);

        QTableWidgetItem *departureItem =
            new QTableWidgetItem(getStopName(trip.departureStopId));
        departureItem->setData(Qt::UserRole, trip.departureStopId);
        tripsTable->setItem(row, 3, departureItem);

        QTableWidgetItem *destinationItem =
            new QTableWidgetItem(getStopName(trip.destinationStopId));
        destinationItem->setData(Qt::UserRole, trip.destinationStopId);
        tripsTable->setItem(row, 4, destinationItem);

        tripsTable->setItem(row, 5,
            new QTableWidgetItem(trip.departureDateTime));

        tripsTable->setItem(row, 6,
            new QTableWidgetItem(trip.arrivalDateTime));

        tripsTable->setItem(row, 7,
            new QTableWidgetItem(trip.operatingDays));
    }
}

void BusTripsPage::searchTrips()
{
    tripsTable->setRowCount(0);

    QList<BusTrip> trips =
        repository.searchTrips(searchInput->text());

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    for (const BusTrip &trip : trips) {
        int row = tripsTable->rowCount();
        tripsTable->insertRow(row);

        QSqlQuery routeQuery(db);
        routeQuery.prepare(
            "SELECT route_code FROM bus_routes "
            "WHERE route_id = :id"
        );
        routeQuery.bindValue(":id", trip.routeId);

        QString routeCode;

        if (routeQuery.exec() && routeQuery.next())
            routeCode = routeQuery.value(0).toString();

        auto getStopName = [&db](int stopId) {
            QSqlQuery query(db);
            query.prepare(
                "SELECT stop_name FROM bus_stops "
                "WHERE stop_id = :id"
            );
            query.bindValue(":id", stopId);

            if (query.exec() && query.next())
                return query.value(0).toString();

            return QString("Unknown");
        };

        tripsTable->setItem(row, 0,
            new QTableWidgetItem(QString::number(trip.tripId)));

        QTableWidgetItem *serviceItem =
            new QTableWidgetItem(trip.serviceNumber);
        serviceItem->setData(Qt::UserRole, trip.description);
        tripsTable->setItem(row, 1, serviceItem);

        QTableWidgetItem *routeItem =
            new QTableWidgetItem(routeCode);
        routeItem->setData(Qt::UserRole, trip.routeId);
        tripsTable->setItem(row, 2, routeItem);

        QTableWidgetItem *departureItem =
            new QTableWidgetItem(getStopName(trip.departureStopId));
        departureItem->setData(Qt::UserRole, trip.departureStopId);
        tripsTable->setItem(row, 3, departureItem);

        QTableWidgetItem *destinationItem =
            new QTableWidgetItem(getStopName(trip.destinationStopId));
        destinationItem->setData(Qt::UserRole, trip.destinationStopId);
        tripsTable->setItem(row, 4, destinationItem);

        tripsTable->setItem(row, 5,
            new QTableWidgetItem(trip.departureDateTime));

        tripsTable->setItem(row, 6,
            new QTableWidgetItem(trip.arrivalDateTime));

        tripsTable->setItem(row, 7,
            new QTableWidgetItem(trip.operatingDays));
    }
}

void BusTripsPage::addTrip()
{
    if (serviceInput->text().trimmed().isEmpty()) {
        QMessageBox::warning(
            this, "Validation",
            "Please enter a service number."
        );
        return;
    }

    if (routeCombo->count() == 0) {
        QMessageBox::warning(
            this, "Route Required",
            "Please create an active bus route first."
        );
        return;
    }

    if (departureCombo->count() == 0 ||
        destinationCombo->count() == 0) {
        QMessageBox::warning(
            this, "Stops Required",
            "Please add bus stops first."
        );
        return;
    }

    if (departureCombo->currentData().toInt() ==
        destinationCombo->currentData().toInt()) {
        QMessageBox::warning(
            this, "Validation",
            "Departure and destination must be different."
        );
        return;
    }

    if (arrivalTimeInput->dateTime() <=
        departureTimeInput->dateTime()) {
        QMessageBox::warning(
            this, "Validation",
            "Arrival time must be later than departure time."
        );
        return;
    }

    BusTrip trip;

    trip.routeId = routeCombo->currentData().toInt();
    trip.serviceNumber = serviceInput->text().trimmed();
    trip.departureStopId = departureCombo->currentData().toInt();
    trip.destinationStopId = destinationCombo->currentData().toInt();

    trip.departureDateTime =
        departureTimeInput->dateTime().toString("yyyy-MM-dd HH:mm");

    trip.arrivalDateTime =
        arrivalTimeInput->dateTime().toString("yyyy-MM-dd HH:mm");

    trip.operatingDays = operatingDaysCombo->currentText();
    trip.description = descriptionInput->text().trimmed();

    if (repository.addTrip(trip)) {
        QMessageBox::information(
            this, "Success",
            "Timetable trip added successfully."
        );

        clearForm();
        loadTrips();
    } else {
        QMessageBox::critical(
            this, "Database Error",
            repository.lastError()
        );
    }
}

void BusTripsPage::updateTrip()
{
    int row = tripsTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(
            this, "Selection",
            "Please select a trip to update."
        );
        return;
    }

    if (serviceInput->text().trimmed().isEmpty()) {
        QMessageBox::warning(
            this, "Validation",
            "Please enter a service number."
        );
        return;
    }

    if (routeCombo->count() == 0 ||
        departureCombo->count() == 0 ||
        destinationCombo->count() == 0) {
        QMessageBox::warning(
            this, "Missing Data",
            "Please create a route and add bus stops first."
        );
        return;
    }

    if (departureCombo->currentData().toInt() ==
        destinationCombo->currentData().toInt()) {
        QMessageBox::warning(
            this, "Validation",
            "Departure and destination must be different."
        );
        return;
    }

    if (arrivalTimeInput->dateTime() <=
        departureTimeInput->dateTime()) {
        QMessageBox::warning(
            this, "Validation",
            "Arrival time must be later than departure time."
        );
        return;
    }

    BusTrip trip;

    trip.tripId = tripsTable->item(row, 0)->text().toInt();
    trip.routeId = routeCombo->currentData().toInt();
    trip.serviceNumber = serviceInput->text().trimmed();
    trip.departureStopId = departureCombo->currentData().toInt();
    trip.destinationStopId = destinationCombo->currentData().toInt();

    trip.departureDateTime =
        departureTimeInput->dateTime().toString("yyyy-MM-dd HH:mm");

    trip.arrivalDateTime =
        arrivalTimeInput->dateTime().toString("yyyy-MM-dd HH:mm");

    trip.operatingDays = operatingDaysCombo->currentText();
    trip.description = descriptionInput->text().trimmed();

    if (repository.updateTrip(trip)) {
        QMessageBox::information(
            this, "Success",
            "Timetable trip updated successfully."
        );

        clearForm();
        loadTrips();
    } else {
        QMessageBox::critical(
            this, "Database Error",
            repository.lastError()
        );
    }
}

void BusTripsPage::deleteTrip()
{
    int row = tripsTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(
            this, "Selection",
            "Please select a trip to delete."
        );
        return;
    }

    int tripId = tripsTable->item(row, 0)->text().toInt();

    auto reply = QMessageBox::question(
        this, "Confirm Delete",
        "Are you sure you want to delete this trip?"
    );

    if (reply != QMessageBox::Yes)
        return;

    if (repository.deleteTrip(tripId)) {
        QMessageBox::information(
            this, "Success",
            "Timetable trip deleted successfully."
        );

        clearForm();
        loadTrips();
    } else {
        QMessageBox::critical(
            this, "Database Error",
            repository.lastError()
        );
    }
}

void BusTripsPage::clearForm()
{
    serviceInput->clear();
    descriptionInput->clear();
    searchInput->clear();

    if (routeCombo->count() > 0)
        routeCombo->setCurrentIndex(0);

    if (departureCombo->count() > 0)
        departureCombo->setCurrentIndex(0);

    if (destinationCombo->count() > 1)
        destinationCombo->setCurrentIndex(1);
    else if (destinationCombo->count() > 0)
        destinationCombo->setCurrentIndex(0);

    departureTimeInput->setDateTime(QDateTime::currentDateTime());
    arrivalTimeInput->setDateTime(
        QDateTime::currentDateTime().addSecs(3600)
    );

    operatingDaysCombo->setCurrentIndex(0);
    tripsTable->clearSelection();
}
void BusTripsPage::exportTripsCSV()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Export Timetable",
        "TransitConnect_Timetable.csv",
        "CSV Files (*.csv)"
    );

    if (fileName.isEmpty())
        return;

    if (!fileName.endsWith(".csv", Qt::CaseInsensitive))
        fileName += ".csv";

    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::critical(
            this,
            "Export Error",
            "Could not create the CSV file:\n" + file.errorString()
        );
        return;
    }

    QString csv;

    // Escape values so commas and quotation marks are valid in CSV.
    auto escapeCSV = [](QString value)
    {
        value.replace("\"", "\"\"");
        return "\"" + value + "\"";
    };

    // Export column headings.
    QStringList headers;

    for (int col = 0; col < tripsTable->columnCount(); col++)
    {
        headers << escapeCSV(
            tripsTable->horizontalHeaderItem(col)->text()
        );
    }

    csv += headers.join(",") + "\n";

    // Export timetable records currently displayed in the table.
    for (int row = 0; row < tripsTable->rowCount(); row++)
    {
        QStringList rowData;

        for (int col = 0; col < tripsTable->columnCount(); col++)
        {
            QTableWidgetItem *item = tripsTable->item(row, col);

            QString value = item ? item->text() : "";

            rowData << escapeCSV(value);
        }

        csv += rowData.join(",") + "\n";
    }

    file.write(csv.toUtf8());
    file.close();

    QMessageBox::information(
        this,
        "Export Successful",
        "Timetable exported successfully!\n\nSaved at:\n" + fileName
    );
}
