#include "BatteryMonitor.h"
#include <algorithm>
#include <cmath>
#include <sstream>

BatteryMonitor::BatteryMonitor()
    : historyList(), recentBuffer(250), nextRecordNum(1001) {}

std::string BatteryMonitor::evaluateReading(double voltage,
                                            double nominalVoltage,
                                            double temperature,
                                            double soc,
                                            double soh,
                                            const HealthThresholds& t) const {
    double voltDevPct = (nominalVoltage > 0.0)
        ? (std::fabs(voltage - nominalVoltage) / nominalVoltage) * 100.0
        : 0.0;

    if (soh < t.minWarningSOH || soc < t.minWarningSOC ||
        temperature > t.maxWarningTemp || voltDevPct > (t.voltageTolerancePct * 1.5)) {
        return "Critical";
    } else if (soh < t.minHealthySOH || soc < t.minHealthySOC ||
               temperature > t.maxHealthyTemp || voltDevPct > t.voltageTolerancePct) {
        return "Warning";
    } else {
        return "Healthy";
    }
}

MonitoringRecord BatteryMonitor::recordSnapshot(const Battery* battery, const HealthThresholds& thresholds) {
    if (battery == nullptr) {
        throw InvalidInputException("Cannot record monitoring snapshot for null Battery.");
    }

    MonitoringRecord rec;
    std::ostringstream idStream;
    idStream << "MON-" << nextRecordNum++;
    rec.recordId = idStream.str();
    rec.batteryId = battery->getId();
    rec.voltage = battery->getVoltage();
    rec.temperature = battery->getTemperature();
    rec.capacity = battery->getCapacity();
    rec.soc = battery->getSOC();
    rec.soh = battery->getSOH();
    rec.status = battery->classifyStatus(thresholds);
    rec.timestamp = getCurrentTimestamp();

    historyList.push_back(rec);
    recentBuffer.add(rec);
    return rec;
}

void BatteryMonitor::addLoadedRecord(const MonitoringRecord& rec) {
    historyList.push_back(rec);
    recentBuffer.add(rec);
    // Keep nextRecordNum ahead of loaded IDs
    if (rec.recordId.size() > 4 && rec.recordId.substr(0, 4) == "MON-") {
        try {
            int num = std::stoi(rec.recordId.substr(4));
            if (num >= nextRecordNum) {
                nextRecordNum = num + 1;
            }
        } catch (...) {
            // Ignore non-numeric suffix
        }
    }
}

std::vector<MonitoringRecord> BatteryMonitor::getHistory(const std::string& batteryIdFilter) const {
    std::vector<MonitoringRecord> result;
    // Syllabus Concept: Iterators (begin() and end()) on std::list
    for (std::list<MonitoringRecord>::const_iterator it = historyList.begin();
         it != historyList.end(); ++it) {
        if (batteryIdFilter.empty() || it->batteryId == batteryIdFilter) {
            result.push_back(*it);
        }
    }
    // Syllabus Concept: std::reverse algorithm to return newest records first
    std::reverse(result.begin(), result.end());
    return result;
}

int BatteryMonitor::countByStatus(const std::string& status) const {
    std::vector<std::string> statuses;
    statuses.reserve(historyList.size());
    for (const MonitoringRecord& rec : historyList) {
        statuses.push_back(rec.status);
    }
    // Syllabus Concept: std::count algorithm
    return static_cast<int>(std::count(statuses.begin(), statuses.end(), status));
}

void BatteryMonitor::clearHistory() {
    historyList.clear();
    recentBuffer.clear();
}

size_t BatteryMonitor::getHistoryCount() const {
    return historyList.size();
}
