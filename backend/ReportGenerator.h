#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include <string>
#include "BatteryManager.h"

/**
 * Syllabus Concept: Friend Class
 * Declared as a friend of Battery and BatteryManager to directly format
 * internal battery records, monitoring history, and alert summaries into reports.
 */
class ReportGenerator {
public:
    ReportGenerator() {}

    std::string generateFleetReport(const BatteryManager& manager) const;
    std::string generateBatteryReport(const BatteryManager& manager, const std::string& batteryId) const;
    void saveReportToFile(const std::string& filePath, const std::string& content) const;
};

#endif // REPORT_GENERATOR_H
