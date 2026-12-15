#include "BatteryAnalyzer.h"
#include <cmath>

BatteryAnalyzer::BatteryAnalyzer() : thresholds() {}

BatteryAnalyzer::BatteryAnalyzer(const HealthThresholds& thresholds)
    : thresholds(thresholds) {}

void BatteryAnalyzer::setThresholds(const HealthThresholds& newThresholds) {
    this->thresholds = newThresholds;
}

const HealthThresholds& BatteryAnalyzer::getThresholds() const {
    return this->thresholds;
}

double BatteryAnalyzer::computeCompositeScore(const double (*metrics)[4]) const {
    if (metrics == nullptr) {
        return 0.0;
    }
    // Syllabus Concept: Pointer arithmetic over array via pointer-to-array
    // metrics[0]=SOH, metrics[1]=SOC, metrics[2]=ThermalScore, metrics[3]=VoltageScore
    const double weights[4] = {0.45, 0.25, 0.15, 0.15};
    const double* valPtr = *metrics;
    const double* wPtr = weights;
    double total = 0.0;
    for (int i = 0; i < 4; ++i) {
        total += (*(valPtr + i)) * (*(wPtr + i));
    }
    return clampValue(total, 0.0, 100.0);
}

AnalysisResult BatteryAnalyzer::analyze(const Battery* battery) const {
    if (battery == nullptr) {
        throw InvalidInputException("Cannot analyze a null Battery pointer.");
    }

    AnalysisResult res;
    res.batteryId = battery->getId();
    res.batteryName = battery->getName();
    res.architecture = battery->getArchitectureName();
    res.soc = battery->calculateSOC();
    res.soh = battery->calculateSOH();

    double nomV = battery->getNominalVoltage();
    res.voltageDeviationPct = (nomV > 0.0)
        ? (std::fabs(battery->getVoltage() - nomV) / nomV) * 100.0
        : 0.0;

    // Rule-based cycle stress factor (1.0 = no stress, lower = higher wear)
    res.cycleStressFactor = clampValue(1.0 - (battery->getCycleCount() * 0.00015), 0.50, 1.0);

    // Polymorphic classification (respects HighVoltageBattery override)
    res.classification = battery->classifyStatus(thresholds);

    if (res.soh >= 90.0 && res.classification == "Healthy") {
        res.condition = "Optimal";
    } else if (res.soh >= thresholds.minHealthySOH && res.classification != "Critical") {
        res.condition = "Fair";
    } else if (res.soh >= thresholds.minWarningSOH) {
        res.condition = "Degraded";
    } else {
        res.condition = "Service / Replace Recommended";
    }

    // Build actionable recommendations
    if (res.soh < thresholds.minWarningSOH) {
        res.recommendations.push_back("SOH is below " + formatMetric(thresholds.minWarningSOH) + "%. Schedule pack capacity & cell-balance inspection.");
    } else if (res.soh < thresholds.minHealthySOH) {
        res.recommendations.push_back("SOH is in the Warning band. Limit DC fast charging to preserve remaining cycle life.");
    }

    if (res.soc < thresholds.minWarningSOC) {
        res.recommendations.push_back("Critical low SOC (" + formatMetric(res.soc) + "%). Charge immediately to prevent deep-discharge cell damage.");
    } else if (res.soc < thresholds.minHealthySOC) {
        res.recommendations.push_back("Low SOC (" + formatMetric(res.soc) + "%). Plan charging session soon.");
    }

    if (battery->getTemperature() > thresholds.maxWarningTemp) {
        res.recommendations.push_back("Over-temperature (" + formatMetric(battery->getTemperature()) + " C). Reduce load and verify thermal cooling loop.");
    } else if (battery->getTemperature() > thresholds.maxHealthyTemp) {
        res.recommendations.push_back("Elevated temperature (" + formatMetric(battery->getTemperature()) + " C). Monitor thermal trend.");
    }

    if (res.voltageDeviationPct > thresholds.voltageTolerancePct) {
        res.recommendations.push_back("Voltage deviates " + formatMetric(res.voltageDeviationPct) + "% from nominal (" + formatMetric(nomV) + " V). Check pack bus & BMS balance.");
    }

    if (res.recommendations.empty()) {
        res.recommendations.push_back("All parameters are within nominal operating thresholds. Continue standard monitoring.");
    }

    res.disclaimer = "Rule-based educational health estimate (not laboratory-grade BMS diagnostics).";
    return res;
}

double BatteryAnalyzer::extractSOH(const Battery& b) { return b.getSOH(); }
double BatteryAnalyzer::extractSOC(const Battery& b) { return b.getSOC(); }
double BatteryAnalyzer::extractVoltage(const Battery& b) { return b.getVoltage(); }
double BatteryAnalyzer::extractTemperature(const Battery& b) { return b.getTemperature(); }
