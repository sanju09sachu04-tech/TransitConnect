
#include "ui/BusStopsPage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QAbstractItemView>
#include <QLabel>
BusStopsPage::BusStopsPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadStops();
}

void BusStopsPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Bus Stop Management");
    title->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #1e293b;"
    );

    mainLayout->addWidget(title);

    QFormLayout *form = new QFormLayout();

    nameInput = new QLineEdit();
    cityInput = new QLineEdit();
    descriptionInput = new QLineEdit();
    searchInput = new QLineEdit();

    nameInput->setPlaceholderText("Enter bus stop name");
    cityInput->setPlaceholderText("Enter city");
    descriptionInput->setPlaceholderText("Enter description");
    searchInput->setPlaceholderText("Search by stop name or city");

    form->addRow("Stop Name:", nameInput);
    form->addRow("City:", cityInput);
    form->addRow("Description:", descriptionInput);

    mainLayout->addLayout(form);

    QHBoxLayout *buttonLayout = new QHBoxLayout();

    QPushButton *addButton = new QPushButton("Add Stop");
    QPushButton *updateButton = new QPushButton("Update Stop");
    QPushButton *deleteButton = new QPushButton("Delete Stop");
    QPushButton *clearButton = new QPushButton("Clear");

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(updateButton);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addWidget(clearButton);

    mainLayout->addLayout(buttonLayout);

    mainLayout->addWidget(searchInput);

    stopsTable = new QTableWidget();
    stopsTable->setColumnCount(4);
    stopsTable->setHorizontalHeaderLabels(
        {"ID", "Stop Name", "City", "Description"}
    );

    stopsTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    stopsTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    stopsTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    stopsTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    mainLayout->addWidget(stopsTable);

    connect(addButton, &QPushButton::clicked,
            this, [this]() { addStop(); });

    connect(updateButton, &QPushButton::clicked,
            this, [this]() { updateStop(); });

    connect(deleteButton, &QPushButton::clicked,
            this, [this]() { deleteStop(); });

    connect(clearButton, &QPushButton::clicked,
            this, [this]() { clearForm(); });

    connect(searchInput, &QLineEdit::textChanged,
            this, [this]() { searchStops(); });

    connect(stopsTable, &QTableWidget::cellClicked,
            this, [this](int row, int) {
        nameInput->setText(stopsTable->item(row, 1)->text());
        cityInput->setText(stopsTable->item(row, 2)->text());
        descriptionInput->setText(stopsTable->item(row, 3)->text());
    });
}

void BusStopsPage::loadStops()
{
    stopsTable->setRowCount(0);

    QList<BusStop> stops = repository.getAllStops();

    for (const BusStop &stop : stops) {
        int row = stopsTable->rowCount();
        stopsTable->insertRow(row);

        stopsTable->setItem(row, 0,
            new QTableWidgetItem(QString::number(stop.stopId)));

        stopsTable->setItem(row, 1,
            new QTableWidgetItem(stop.stopName));

        stopsTable->setItem(row, 2,
            new QTableWidgetItem(stop.city));

        stopsTable->setItem(row, 3,
            new QTableWidgetItem(stop.description));
    }
}

void BusStopsPage::searchStops()
{
    stopsTable->setRowCount(0);

    QList<BusStop> stops =
        repository.searchStops(searchInput->text());

    for (const BusStop &stop : stops) {
        int row = stopsTable->rowCount();
        stopsTable->insertRow(row);

        stopsTable->setItem(row, 0,
            new QTableWidgetItem(QString::number(stop.stopId)));

        stopsTable->setItem(row, 1,
            new QTableWidgetItem(stop.stopName));

        stopsTable->setItem(row, 2,
            new QTableWidgetItem(stop.city));

        stopsTable->setItem(row, 3,
            new QTableWidgetItem(stop.description));
    }
}

void BusStopsPage::addStop()
{
    if (nameInput->text().trimmed().isEmpty() ||
        cityInput->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validation",
            "Stop name and city are required.");
        return;
    }

    BusStop stop;
    stop.stopName = nameInput->text();
    stop.city = cityInput->text();
    stop.description = descriptionInput->text();

    if (repository.addStop(stop)) {
        QMessageBox::information(this, "Success",
            "Bus stop added successfully.");
        clearForm();
        loadStops();
    } else {
        QMessageBox::critical(this, "Database Error",
            repository.lastError());
    }
}

void BusStopsPage::updateStop()
{
    int row = stopsTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Selection",
            "Please select a bus stop to update.");
        return;
    }

    if (nameInput->text().trimmed().isEmpty() ||
        cityInput->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validation",
            "Stop name and city are required.");
        return;
    }

    BusStop stop;
    stop.stopId = stopsTable->item(row, 0)->text().toInt();
    stop.stopName = nameInput->text();
    stop.city = cityInput->text();
    stop.description = descriptionInput->text();

    if (repository.updateStop(stop)) {
        QMessageBox::information(this, "Success",
            "Bus stop updated successfully.");
        clearForm();
        loadStops();
    } else {
        QMessageBox::critical(this, "Database Error",
            repository.lastError());
    }
}

void BusStopsPage::deleteStop()
{
    int row = stopsTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Selection",
            "Please select a bus stop to delete.");
        return;
    }

    int stopId = stopsTable->item(row, 0)->text().toInt();

    auto reply = QMessageBox::question(this, "Confirm Delete",
        "Are you sure you want to delete this bus stop?");

    if (reply != QMessageBox::Yes) {
        return;
    }

    if (repository.deleteStop(stopId)) {
        QMessageBox::information(this, "Success",
            "Bus stop deleted successfully.");
        clearForm();
        loadStops();
    } else {
        QMessageBox::critical(this, "Database Error",
            repository.lastError());
    }
}

void BusStopsPage::clearForm()
{
    nameInput->clear();
    cityInput->clear();
    descriptionInput->clear();
    searchInput->clear();
    stopsTable->clearSelection();
}
