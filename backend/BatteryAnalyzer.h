#ifndef BATTERY_ANALYZER_H
#define BATTERY_ANALYZER_H

#include <string>
#include <vector>
#include "Battery.h"
#include "Common.h"

struct AnalysisResult {
    std::string batteryId;
    std::string batteryName;
    std::string architecture;
    double soc;
    double soh;
    double voltageDeviationPct;
    double cycleStressFactor;
    std::string classification; // Healthy, Warning, Critical
    std::string condition;      // Optimal, Fair, Degraded, Replace Recommended
    std::vector<std::string> recommendations;
    std::string disclaimer;
};

/**
 * Rule-based EV Battery Health Analyzer.
 * Uses documented formulas and configurable HealthThresholds.
 */
class BatteryAnalyzer {
private:
    HealthThresholds thresholds;

public:
    BatteryAnalyzer();
    explicit BatteryAnalyzer(const HealthThresholds& thresholds);

    void setThresholds(const HealthThresholds& newThresholds);
    const HealthThresholds& getThresholds() const;

    // Passes pointer to Battery (base-class or concrete pointer)
    AnalysisResult analyze(const Battery* battery) const;

    // Uses pointer arithmetic and pointer-to-array for metric summary
    double computeCompositeScore(const double (*metrics)[4]) const;

    // Static extractors usable as function pointers with computeAverage<Battery>
    static double extractSOH(const Battery& b);
    static double extractSOC(const Battery& b);
    static double extractVoltage(const Battery& b);
    static double extractTemperature(const Battery& b);
};

#endif // BATTERY_ANALYZER_H
