#ifndef RISKSIMULATORPAGE_H
#define RISKSIMULATORPAGE_H

#include <QWidget>
#include "services/RiskAnalysisService.h"
#include "database/SimulationRepository.h"

class QComboBox;
class QSpinBox;
class QLabel;
class QDateTimeEdit;

class RiskSimulatorPage : public QWidget
{
public:
    explicit RiskSimulatorPage(QWidget *parent = nullptr);

private:
    RiskAnalysisService riskService;
    SimulationRepository simulationRepository;

    QComboBox *firstTripCombo;
    QComboBox *connectingTripCombo;

    QSpinBox *expectedDelayInput;
    QSpinBox *transferBufferInput;

    QLabel *availableTimeLabel;
    QLabel *remainingTimeLabel;
    QLabel *riskCategoryLabel;
    QLabel *recommendationLabel;

    void setupUI();
    void loadTrips();
    void calculateRisk();
};

#endif