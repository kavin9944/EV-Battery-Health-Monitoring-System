#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include <list>
#include <vector>
#include <string>
#include "Battery.h"
#include "Common.h"

/**
 * Monitors live/recorded battery telemetry and maintains monitoring history
 * using std::list and HistoryBuffer<MonitoringRecord>.
 */
class BatteryMonitor {
private:
    std::list<MonitoringRecord> historyList;
    HistoryBuffer<MonitoringRecord> recentBuffer;
    int nextRecordNum;

public:
    BatteryMonitor();

    // Classifies a reading using clear if-else-if-else rules
    std::string evaluateReading(double voltage,
                                double nominalVoltage,
                                double temperature,
                                double soc,
                                double soh,
                                const HealthThresholds& thresholds) const;

    // Captures a snapshot from a Battery pointer into history
    MonitoringRecord recordSnapshot(const Battery* battery, const HealthThresholds& thresholds);

    // Loads existing history records (e.g., from CSV)
    void addLoadedRecord(const MonitoringRecord& rec);

    // Returns recent records (newest first using std::reverse)
    std::vector<MonitoringRecord> getHistory(const std::string& batteryIdFilter = "") const;

    // Counts records matching a specific status using std::count_if / loop
    int countByStatus(const std::string& status) const;

    void clearHistory();
    size_t getHistoryCount() const;
};

#endif // BATTERY_MONITOR_H
