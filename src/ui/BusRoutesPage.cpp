
#include "ui/BusRoutesPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QAbstractItemView>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

BusRoutesPage::BusRoutesPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadStops();
    loadRoutes();
}

void BusRoutesPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Bus Route Management");
    title->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );
    mainLayout->addWidget(title);

    QFormLayout *form = new QFormLayout();

    codeInput = new QLineEdit();
    nameInput = new QLineEdit();
    sourceCombo = new QComboBox();
    destinationCombo = new QComboBox();
    activeCheckBox = new QCheckBox("Active");
    activeCheckBox->setChecked(true);
    searchInput = new QLineEdit();

    codeInput->setPlaceholderText("Example: R001");
    nameInput->setPlaceholderText("Enter route name");

    form->addRow("Route Code:", codeInput);
    form->addRow("Route Name:", nameInput);
    form->addRow("Source Stop:", sourceCombo);
    form->addRow("Destination Stop:", destinationCombo);
    form->addRow("Route Status:", activeCheckBox);

    mainLayout->addLayout(form);

    QHBoxLayout *buttonLayout = new QHBoxLayout();

    QPushButton *addButton = new QPushButton("Add Route");
    QPushButton *updateButton = new QPushButton("Update Route");
    QPushButton *deleteButton = new QPushButton("Delete Route");
    QPushButton *clearButton = new QPushButton("Clear");

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(updateButton);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addWidget(clearButton);

    mainLayout->addLayout(buttonLayout);

    searchInput->setPlaceholderText("Search by route code or name");
    mainLayout->addWidget(searchInput);

    routesTable = new QTableWidget();
    routesTable->setColumnCount(7);

    routesTable->setHorizontalHeaderLabels({
        "ID", "Route Code", "Route Name",
        "Source Stop", "Destination Stop", "Status", "Source ID"
    });

    routesTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    routesTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    routesTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    routesTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    // The source ID column is only for internal use.
    routesTable->setColumnHidden(6, true);

    mainLayout->addWidget(routesTable);

    connect(addButton, &QPushButton::clicked,
            this, [this]() { addRoute(); });

    connect(updateButton, &QPushButton::clicked,
            this, [this]() { updateRoute(); });

    connect(deleteButton, &QPushButton::clicked,
            this, [this]() { deleteRoute(); });

    connect(clearButton, &QPushButton::clicked,
            this, [this]() { clearForm(); });

    connect(searchInput, &QLineEdit::textChanged,
            this, [this]() { searchRoutes(); });

    connect(routesTable, &QTableWidget::cellClicked,
            this, [this](int row, int) {
        codeInput->setText(routesTable->item(row, 1)->text());
        nameInput->setText(routesTable->item(row, 2)->text());

        int sourceId = routesTable->item(row, 6)->text().toInt();
        int destinationId = routesTable->item(row, 4)->data(Qt::UserRole).toInt();

        sourceCombo->setCurrentIndex(
            sourceCombo->findData(sourceId)
        );

        destinationCombo->setCurrentIndex(
            destinationCombo->findData(destinationId)
        );

        activeCheckBox->setChecked(
            routesTable->item(row, 5)->text() == "Active"
        );
    });
}

void BusRoutesPage::loadStops()
{
    sourceCombo->clear();
    destinationCombo->clear();

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        QMessageBox::critical(
            this, "Database Error",
            "Database connection is not open."
        );
        return;
    }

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
        int stopId = query.value(0).toInt();

        QString stopLabel =
            query.value(1).toString() + " - " +
            query.value(2).toString();

        sourceCombo->addItem(stopLabel, stopId);
        destinationCombo->addItem(stopLabel, stopId);
    }
}

void BusRoutesPage::loadRoutes()
{
    routesTable->setRowCount(0);

    QList<BusRoute> routes = repository.getAllRoutes();

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    for (const BusRoute &route : routes) {
        int row = routesTable->rowCount();
        routesTable->insertRow(row);

        QString sourceName;
        QString destinationName;

        QSqlQuery query(db);

        query.prepare(
            "SELECT stop_name, city FROM bus_stops "
            "WHERE stop_id = :id"
        );
        query.bindValue(":id", route.sourceStopId);

        if (query.exec() && query.next()) {
            sourceName = query.value(0).toString()
                + " - " + query.value(1).toString();
        }

        query.prepare(
            "SELECT stop_name, city FROM bus_stops "
            "WHERE stop_id = :id"
        );
        query.bindValue(":id", route.destinationStopId);

        if (query.exec() && query.next()) {
            destinationName = query.value(0).toString()
                + " - " + query.value(1).toString();
        }

        routesTable->setItem(row, 0,
            new QTableWidgetItem(QString::number(route.routeId)));

        routesTable->setItem(row, 1,
            new QTableWidgetItem(route.routeCode));

        routesTable->setItem(row, 2,
            new QTableWidgetItem(route.routeName));

        routesTable->setItem(row, 3,
            new QTableWidgetItem(sourceName));

        QTableWidgetItem *destinationItem =
            new QTableWidgetItem(destinationName);

        destinationItem->setData(
            Qt::UserRole, route.destinationStopId
        );

        routesTable->setItem(row, 4, destinationItem);

        routesTable->setItem(row, 5,
            new QTableWidgetItem(
                route.isActive ? "Active" : "Inactive"
            ));

        routesTable->setItem(row, 6,
            new QTableWidgetItem(
                QString::number(route.sourceStopId)
            ));
    }
}

void BusRoutesPage::searchRoutes()
{
    routesTable->setRowCount(0);

    QList<BusRoute> routes =
        repository.searchRoutes(searchInput->text());

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    for (const BusRoute &route : routes) {
        int row = routesTable->rowCount();
        routesTable->insertRow(row);

        QString sourceName;
        QString destinationName;

        QSqlQuery query(db);

        query.prepare(
            "SELECT stop_name, city FROM bus_stops "
            "WHERE stop_id = :id"
        );
        query.bindValue(":id", route.sourceStopId);

        if (query.exec() && query.next()) {
            sourceName = query.value(0).toString()
                + " - " + query.value(1).toString();
        }

        query.prepare(
            "SELECT stop_name, city FROM bus_stops "
            "WHERE stop_id = :id"
        );
        query.bindValue(":id", route.destinationStopId);

        if (query.exec() && query.next()) {
            destinationName = query.value(0).toString()
                + " - " + query.value(1).toString();
        }

        routesTable->setItem(row, 0,
            new QTableWidgetItem(QString::number(route.routeId)));

        routesTable->setItem(row, 1,
            new QTableWidgetItem(route.routeCode));

        routesTable->setItem(row, 2,
            new QTableWidgetItem(route.routeName));

        routesTable->setItem(row, 3,
            new QTableWidgetItem(sourceName));

        QTableWidgetItem *destinationItem =
            new QTableWidgetItem(destinationName);

        destinationItem->setData(
            Qt::UserRole, route.destinationStopId
        );

        routesTable->setItem(row, 4, destinationItem);

        routesTable->setItem(row, 5,
            new QTableWidgetItem(
                route.isActive ? "Active" : "Inactive"
            ));

        routesTable->setItem(row, 6,
            new QTableWidgetItem(
                QString::number(route.sourceStopId)
            ));
    }
}

void BusRoutesPage::addRoute()
{
    if (codeInput->text().trimmed().isEmpty() ||
        nameInput->text().trimmed().isEmpty()) {
        QMessageBox::warning(
            this, "Validation",
            "Route code and route name are required."
        );
        return;
    }

    if (sourceCombo->count() < 2 ||
        destinationCombo->count() < 2) {
        QMessageBox::warning(
            this, "Bus Stops Required",
            "Add at least two bus stops before creating a route."
        );
        return;
    }

    int sourceId = sourceCombo->currentData().toInt();
    int destinationId = destinationCombo->currentData().toInt();

    if (sourceId == destinationId) {
        QMessageBox::warning(
            this, "Validation",
            "Source and destination must be different."
        );
        return;
    }

    BusRoute route;
    route.routeCode = codeInput->text().trimmed();
    route.routeName = nameInput->text().trimmed();
    route.sourceStopId = sourceId;
    route.destinationStopId = destinationId;
    route.isActive = activeCheckBox->isChecked();

    if (repository.addRoute(route)) {
        QMessageBox::information(
            this, "Success",
            "Bus route added successfully."
        );
        clearForm();
        loadRoutes();
    } else {
        QMessageBox::critical(
            this, "Database Error",
            repository.lastError()
        );
    }
}

void BusRoutesPage::updateRoute()
{
    int row = routesTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(
            this, "Selection",
            "Please select a route to update."
        );
        return;
    }

    if (codeInput->text().trimmed().isEmpty() ||
        nameInput->text().trimmed().isEmpty()) {
        QMessageBox::warning(
            this, "Validation",
            "Route code and route name are required."
        );
        return;
    }

    if (sourceCombo->count() < 2 ||
        destinationCombo->count() < 2) {
        QMessageBox::warning(
            this, "Bus Stops Required",
            "At least two bus stops are required."
        );
        return;
    }

    int sourceId = sourceCombo->currentData().toInt();
    int destinationId = destinationCombo->currentData().toInt();

    if (sourceId == destinationId) {
        QMessageBox::warning(
            this, "Validation",
            "Source and destination must be different."
        );
        return;
    }

    BusRoute route;
    route.routeId = routesTable->item(row, 0)->text().toInt();
    route.routeCode = codeInput->text().trimmed();
    route.routeName = nameInput->text().trimmed();
    route.sourceStopId = sourceId;
    route.destinationStopId = destinationId;
    route.isActive = activeCheckBox->isChecked();

    if (repository.updateRoute(route)) {
        QMessageBox::information(
            this, "Success",
            "Bus route updated successfully."
        );
        clearForm();
        loadRoutes();
    } else {
        QMessageBox::critical(
            this, "Database Error",
            repository.lastError()
        );
    }
}

void BusRoutesPage::deleteRoute()
{
    int row = routesTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(
            this, "Selection",
            "Please select a route to delete."
        );
        return;
    }

    int routeId =
        routesTable->item(row, 0)->text().toInt();

    auto reply = QMessageBox::question(
        this, "Confirm Delete",
        "Are you sure you want to delete this route?"
    );

    if (reply != QMessageBox::Yes) {
        return;
    }

    if (repository.deleteRoute(routeId)) {
        QMessageBox::information(
            this, "Success",
            "Bus route deleted successfully."
        );
        clearForm();
        loadRoutes();
    } else {
        QMessageBox::critical(
            this, "Database Error",
            repository.lastError()
        );
    }
}

void BusRoutesPage::clearForm()
{
    codeInput->clear();
    nameInput->clear();
    searchInput->clear();

    if (sourceCombo->count() > 0)
        sourceCombo->setCurrentIndex(0);

    if (destinationCombo->count() > 0)
        destinationCombo->setCurrentIndex(0);

    activeCheckBox->setChecked(true);
    routesTable->clearSelection();
}
