#include "ui/SettingsPage.h"

#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadSettings();
}

void SettingsPage::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *heading = new QLabel("Application Settings");
    heading->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #172554;"
    );

    QLabel *description = new QLabel(
        "Customize connection buffers and risk classification thresholds."
    );

    QGroupBox *settingsBox = new QGroupBox("Risk Configuration");
    QFormLayout *formLayout = new QFormLayout(settingsBox);

    transferBufferInput = new QSpinBox();
    transferBufferInput->setRange(0, 120);
    transferBufferInput->setSuffix(" minutes");

    lowRiskInput = new QSpinBox();
    lowRiskInput->setRange(1, 300);
    lowRiskInput->setSuffix(" minutes");

    mediumRiskInput = new QSpinBox();
    mediumRiskInput->setRange(0, 299);
    mediumRiskInput->setSuffix(" minutes");

    formLayout->addRow(
        "Default Transfer Buffer:",
        transferBufferInput
    );

    formLayout->addRow(
        "Low Risk Minimum Remaining Time:",
        lowRiskInput
    );

    formLayout->addRow(
        "Medium Risk Minimum Remaining Time:",
        mediumRiskInput
    );

    QLabel *note = new QLabel(
        "Risk rules:\n"
        "Low Risk: Remaining time is at least the Low Risk threshold.\n"
        "Medium Risk: Remaining time is at least the Medium Risk threshold "
        "but below the Low Risk threshold.\n"
        "High Risk: Remaining time is below the Medium Risk threshold."
    );

    note->setWordWrap(true);

    QPushButton *saveButton = new QPushButton("Save Settings");
    QPushButton *resetButton = new QPushButton("Reset Defaults");

    saveButton->setStyleSheet(
        "background-color: #2563eb; color: white;"
        "padding: 10px; font-weight: bold; border-radius: 5px;"
    );

    statusLabel = new QLabel("Settings ready.");

    mainLayout->addWidget(heading);
    mainLayout->addWidget(description);
    mainLayout->addWidget(settingsBox);
    mainLayout->addWidget(note);
    mainLayout->addWidget(saveButton);
    mainLayout->addWidget(resetButton);
    mainLayout->addWidget(statusLabel);
    mainLayout->addStretch();

    connect(saveButton, &QPushButton::clicked,
            this, &SettingsPage::saveSettings);

    connect(resetButton, &QPushButton::clicked,
            this, &SettingsPage::resetSettings);
}

void SettingsPage::loadSettings()
{
    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        statusLabel->setText("Database connection is not available.");
        return;
    }

    int transferBuffer = 5;
    int lowRisk = 11;
    int mediumRisk = 1;

    QSqlQuery query(db);

    if (!query.exec(
        "SELECT setting_key, setting_value FROM app_settings"
    )) {
        statusLabel->setText(
            "Could not load settings: " + query.lastError().text()
        );
        return;
    }

    while (query.next()) {
        QString key = query.value(0).toString();
        int value = query.value(1).toInt();

        if (key == "transfer_buffer")
            transferBuffer = value;
        else if (key == "low_risk_threshold")
            lowRisk = value;
        else if (key == "medium_risk_threshold")
            mediumRisk = value;
    }

    transferBufferInput->setValue(transferBuffer);
    lowRiskInput->setValue(lowRisk);
    mediumRiskInput->setValue(mediumRisk);

    statusLabel->setText("Settings loaded successfully.");
}

void SettingsPage::saveSettings()
{
    int transferBuffer = transferBufferInput->value();
    int lowRisk = lowRiskInput->value();
    int mediumRisk = mediumRiskInput->value();

    if (mediumRisk >= lowRisk) {
        QMessageBox::warning(
            this,
            "Invalid Thresholds",
            "The Medium Risk threshold must be lower than "
            "the Low Risk threshold."
        );
        return;
    }

    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (!db.isOpen()) {
        statusLabel->setText("Database connection is not available.");
        return;
    }

    QSqlQuery query(db);

    if (!db.transaction()) {
        statusLabel->setText(
            "Could not start transaction: " + db.lastError().text()
        );
        return;
    }

    query.prepare(
        "INSERT OR REPLACE INTO app_settings "
        "(setting_key, setting_value) VALUES (:key, :value)"
    );

    const QList<QPair<QString, int>> settings = {
        {"transfer_buffer", transferBuffer},
        {"low_risk_threshold", lowRisk},
        {"medium_risk_threshold", mediumRisk}
    };

    for (const auto &setting : settings) {
        query.bindValue(":key", setting.first);
        query.bindValue(":value", QString::number(setting.second));

        if (!query.exec()) {
            db.rollback();
            statusLabel->setText(
                "Could not save settings: " + query.lastError().text()
            );
            return;
        }
    }

    if (!db.commit()) {
        db.rollback();
        statusLabel->setText(
            "Could not commit settings: " + db.lastError().text()
        );
        return;
    }

    statusLabel->setText("Settings saved successfully.");
    QMessageBox::information(
        this, "Settings Saved",
        "Your settings have been saved successfully."
    );
}

void SettingsPage::resetSettings()
{
    transferBufferInput->setValue(5);
    lowRiskInput->setValue(11);
    mediumRiskInput->setValue(1);

    saveSettings();
}