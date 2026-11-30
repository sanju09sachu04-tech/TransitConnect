#include "ui/SimulationHistoryPage.h"

#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>

SimulationHistoryPage::SimulationHistoryPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadHistory();
}

void SimulationHistoryPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *heading = new QLabel("Simulation History");
    heading->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );

    QLabel *description = new QLabel(
        "View previously performed connection risk simulations."
    );

    QPushButton *refreshButton = new QPushButton("Refresh History");
    QPushButton *exportButton = new QPushButton("Export CSV");

exportButton->setStyleSheet(
    "background-color: #16a34a; color: white;"
    "padding: 8px; font-weight: bold; border-radius: 5px;"
);

    statusLabel = new QLabel("Loading simulation records...");

    historyTable = new QTableWidget();
    historyTable->setColumnCount(10);

    historyTable->setHorizontalHeaderLabels({
        "ID",
        "Date & Time",
        "First Bus",
        "Connecting Bus",
        "Delay",
        "Buffer",
        "Available",
        "Remaining",
        "Risk",
        "Recommendation"
    });

    historyTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents
    );

    historyTable->horizontalHeader()->setStretchLastSection(true);

    historyTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    historyTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    mainLayout->addWidget(heading);
    mainLayout->addWidget(description);
    mainLayout->addWidget(refreshButton);
    mainLayout->addWidget(exportButton);
    mainLayout->addWidget(statusLabel);
    mainLayout->addWidget(historyTable);

    connect(refreshButton, &QPushButton::clicked,
            this, &SimulationHistoryPage::loadHistory);
    connect(exportButton, &QPushButton::clicked,
        this, &SimulationHistoryPage::exportCSV);
}

void SimulationHistoryPage::loadHistory()
{
    historyTable->setRowCount(0);

    QList<SimulationRecord> records =
        repository.getAllSimulations();

    if (!repository.lastError().isEmpty()) {
        statusLabel->setText(
            "Database Error: " + repository.lastError()
        );
        return;
    }

    for (const SimulationRecord &record : records) {
        int row = historyTable->rowCount();
        historyTable->insertRow(row);

        historyTable->setItem(
            row, 0,
            new QTableWidgetItem(
                QString::number(record.simulationId)
            )
        );

        historyTable->setItem(
            row, 1,
            new QTableWidgetItem(record.analysisDateTime)
        );

        historyTable->setItem(
            row, 2,
            new QTableWidgetItem(record.firstServiceNumber)
        );

        historyTable->setItem(
            row, 3,
            new QTableWidgetItem(record.connectingServiceNumber)
        );

        historyTable->setItem(
            row, 4,
            new QTableWidgetItem(
                QString::number(record.expectedDelay)
            )
        );

        historyTable->setItem(
            row, 5,
            new QTableWidgetItem(
                QString::number(record.transferBuffer)
            )
        );

        historyTable->setItem(
            row, 6,
            new QTableWidgetItem(
                QString::number(record.availableMinutes)
            )
        );

        historyTable->setItem(
            row, 7,
            new QTableWidgetItem(
                QString::number(record.remainingMinutes)
            )
        );

        historyTable->setItem(
            row, 8,
            new QTableWidgetItem(record.riskCategory)
        );

        historyTable->setItem(
            row, 9,
            new QTableWidgetItem(record.recommendation)
        );
    }

    statusLabel->setText(
        QString::number(records.size()) +
        " simulation record(s) found."
    );
}
void SimulationHistoryPage::exportCSV()
{
    if (historyTable->rowCount() == 0) {
        QMessageBox::information(
            this,
            "No Records",
            "There are no simulation records to export."
        );
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Export Simulation History",
        "TransitConnect_Simulation_History.csv",
        "CSV Files (*.csv)"
    );

    if (filePath.isEmpty()) {
        return;
    }

    if (!filePath.endsWith(".csv", Qt::CaseInsensitive)) {
        filePath += ".csv";
    }

    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(
            this,
            "Export Error",
            "Could not create the CSV file:\n" + file.errorString()
        );
        return;
    }

    auto escapeCSV = [](QString value) {
        value.replace("\"", "\"\"");
        return "\"" + value + "\"";
    };

    QString csv;

    // Export column headings
    for (int column = 0;
         column < historyTable->columnCount();
         column++) {

        if (column > 0)
            csv += ",";

        csv += escapeCSV(
            historyTable->horizontalHeaderItem(column)->text()
        );
    }

    csv += "\n";

    // Export table records
    for (int row = 0;
         row < historyTable->rowCount();
         row++) {

        for (int column = 0;
             column < historyTable->columnCount();
             column++) {

            if (column > 0)
                csv += ",";

            QTableWidgetItem *item =
                historyTable->item(row, column);

            csv += escapeCSV(
                item ? item->text() : ""
            );
        }

        csv += "\n";
    }

    QByteArray data = csv.toUtf8();

    if (file.write(data) != data.size()) {
        QMessageBox::critical(
            this,
            "Export Error",
            "Could not write all simulation records."
        );
        file.close();
        return;
    }

    file.close();

    QMessageBox::information(
        this,
        "Export Successful",
        "Simulation history exported successfully!"
    );
}