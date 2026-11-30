
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QStackedWidget>
#include <QStringList>
#include <QMessageBox>
#include <QDir>
#include <QCoreApplication>
#include <QFileInfo>

#include "database/DatabaseManager.h"
#include "ui/BusStopsPage.h"
#include "ui/BusRoutesPage.h"
#include "ui/BusTripsPage.h"
#include "ui/JourneyPlannerPage.h"
#include "ui/RiskSimulatorPage.h"
#include "ui/SimulationHistoryPage.h"
#include "ui/AnalyticsPage.h"
#include "ui/SettingsPage.h"
#include "ui/DashboardPage.h"

QString resolveDatabasePath()
{
    const QStringList candidates = {
        QDir::current().filePath("database/transitconnect.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("database/transitconnect.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../database/transitconnect.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../database/transitconnect.db")
    };

    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            return QDir::cleanPath(path);
        }
    }

    return QDir::cleanPath(candidates.first());
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Initialize SQLite database
    DatabaseManager databaseManager;

    QString databasePath = resolveDatabasePath();

    if (!databaseManager.openDatabase(databasePath)) {
        QMessageBox::critical(
            nullptr,
            "Database Error",
            databaseManager.lastError()
        );
        return 1;
    }

    QMainWindow window;
    window.setWindowTitle("TransitConnect - Public Transport Simulator");
    window.resize(1100, 700);

    QWidget *centralWidget = new QWidget();
    window.setCentralWidget(centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    // Sidebar
    QFrame *sidebar = new QFrame();
    sidebar->setFixedWidth(240);
    sidebar->setStyleSheet(
        "background-color: #172554; color: white;"
    );

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);

    QLabel *logo = new QLabel("TRANSITCONNECT");
    logo->setStyleSheet(
        "color: #ffffff; font-size: 16px; font-weight: bold; padding: 14px 12px;"
    );
    sidebarLayout->addWidget(logo);

    // Main content area
    QStackedWidget *pages = new QStackedWidget();

    QStringList menuItems = {
        "Dashboard",
        "Bus Stops",
        "Bus Routes",
        "Timetable",
        "Journey Planner",
        "Risk Simulator",
        "Simulation History",
        "Analytics",
        "Settings"
    };

    for (const QString &item : menuItems) {

        QWidget *page = nullptr;

        // Open the actual Bus Stops module
        if (item == "Dashboard") {
         page = new DashboardPage();
            }
        else if (item == "Bus Stops") {
         page = new BusStopsPage();
            }
        else if (item == "Bus Routes") {
            page = new BusRoutesPage();
            }
        else if (item == "Timetable") {
            page = new BusTripsPage();
            }
        else if (item == "Journey Planner") {
            page = new JourneyPlannerPage();
            }
        else if (item == "Risk Simulator") {
            page = new RiskSimulatorPage();
            }
        else if (item == "Simulation History") {
            page = new SimulationHistoryPage();
            }
        else if (item == "Analytics") {
            page = new AnalyticsPage();
            }
        else if (item == "Settings") {
            page = new SettingsPage();
            }
        else {

            // Placeholder pages for remaining modules
            page = new QWidget();
            page->setStyleSheet(
                "background-color: #f1f5f9;"
            );

            QVBoxLayout *pageLayout = new QVBoxLayout(page);

            QLabel *heading = new QLabel(
                item == "Dashboard"
                    ? "Welcome to TransitConnect"
                    : item
            );

            heading->setStyleSheet(
                "font-size: 28px;"
                "font-weight: bold;"
                "color: #172554;"
                "padding: 15px;"
            );

            QLabel *description = new QLabel(
                "Public Transport Missed-Connection Risk Simulator"
            );

            description->setStyleSheet(
                "font-size: 16px;"
                "color: #475569;"
                "padding-left: 15px;"
            );

            QLabel *status = new QLabel(
                item == "Dashboard"
                    ? "Your transit connection analysis system is ready."
                    : item + " page is ready for implementation."
            );

            status->setWordWrap(true);
            status->setStyleSheet(
                "font-size: 18px;"
                "color: #15803d;"
                "background-color: white;"
                "padding: 25px;"
                "border-radius: 10px;"
            );

            pageLayout->addWidget(heading);
            pageLayout->addWidget(description);
            pageLayout->addSpacing(30);
            pageLayout->addWidget(status);
            pageLayout->addStretch();
        }

        pages->addWidget(page);

        // Sidebar button
        QPushButton *button = new QPushButton(item);

        button->setStyleSheet(
            "QPushButton {"
            "color: white;"
            "background-color: transparent;"
            "border: none;"
            "text-align: left;"
            "padding: 12px;"
            "font-size: 14px;"
            "}"
            "QPushButton:hover {"
            "background-color: #2563eb;"
            "}"
        );

        sidebarLayout->addWidget(button);

        int pageIndex = pages->count() - 1;

        QObject::connect(
            button,
            &QPushButton::clicked,
            &window,
            [pages, pageIndex]() {
                pages->setCurrentIndex(pageIndex);
            }
        );
    }

    sidebarLayout->addStretch();

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(pages, 1);

    window.show();

    return app.exec();
}
