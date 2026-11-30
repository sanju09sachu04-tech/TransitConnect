#include "services/RiskAnalysisService.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

RiskResult RiskAnalysisService::analyzeRisk(
    int availableMinutes,
    int expectedDelay,
    int transferBuffer
)
{
    RiskResult result;

    result.availableMinutes = availableMinutes;
    result.expectedDelay = expectedDelay;
    result.transferBuffer = transferBuffer;

    // Calculate remaining connection time
    result.remainingMinutes =
        availableMinutes - expectedDelay - transferBuffer;

    // Default risk thresholds
    int lowRiskThreshold = 11;
    int mediumRiskThreshold = 1;

    // Read customized thresholds from SQLite
    QSqlDatabase db =
        QSqlDatabase::database("TransitConnectConnection");

    if (db.isOpen())
    {
        QSqlQuery query(db);

        if (query.exec(
            "SELECT setting_key, setting_value FROM app_settings"
        ))
        {
            while (query.next())
            {
                QString key = query.value(0).toString();
                int value = query.value(1).toInt();

                if (key == "low_risk_threshold")
                    lowRiskThreshold = value;

                else if (key == "medium_risk_threshold")
                    mediumRiskThreshold = value;
            }
        }
    }

    // Classify connection risk
    if (result.remainingMinutes < mediumRiskThreshold)
    {
        result.riskCategory = "High";

        result.recommendation =
            "High Risk: You may miss the connecting bus. "
            "Consider choosing an alternative connection.";
    }
    else if (result.remainingMinutes < lowRiskThreshold)
    {
        result.riskCategory = "Medium";

        result.recommendation =
            "Medium Risk: The connection is tight. "
            "Try to reach the transfer stop as quickly as possible.";
    }
    else
    {
        result.riskCategory = "Low";

        result.recommendation =
            "Low Risk: Sufficient time is available "
            "to catch the connecting bus.";
    }

    return result;
}