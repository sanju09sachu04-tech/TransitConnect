#ifndef RISKANALYSISSERVICE_H
#define RISKANALYSISSERVICE_H

#include "models/RiskResult.h"

class RiskAnalysisService
{
public:
    RiskResult analyzeRisk(
        int availableMinutes,
        int expectedDelay,
        int transferBuffer
    );
};

#endif