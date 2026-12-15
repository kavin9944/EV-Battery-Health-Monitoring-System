#include "AlertManager.h"
#include <cmath>
#include <sstream>
#include <algorithm>

int AlertManager::nextAlertNumber = 2001;

AlertManager::AlertManager() {}

void AlertManager::enqueueAlert(const std::string& batteryId,
                                const std::string& alertType,
                                const std::string& message,
                                const std::string& severity) {
    std::string key = batteryId + ":" + alertType + ":" + severity;
    if (activeAlertKeys.find(key) != activeAlertKeys.end()) {
        return; // Prevent duplicate unacknowledged alert for same condition
    }

    AlertRecord rec;
    std::ostringstream oss;
    oss << "ALT-" << nextAlertNumber++;
    rec.alertId = oss.str();
    rec.batteryId = batteryId;
    rec.message = message;
    rec.severity = severity;
    rec.acknowledged = false;
    rec.timestamp = getCurrentTimestamp();

    pendingQueue.push(rec);
    activeAlertKeys.insert(key);
}

void AlertManager::processQueue() {
    // Syllabus Concept: std::queue FIFO processing
    while (!pendingQueue.empty()) {
        alertHistory.push_back(pendingQueue.front());
        pendingQueue.pop();
    }
}

int AlertManager::evaluateBattery(const Battery* battery, const HealthThresholds& t) {
    if (battery == nullptr) {
        return 0;
    }

    size_t beforeCount = alertHistory.size();
    const std::string& id = battery->getId();

    // 1. Low SOC check
    if (battery->getSOC() < t.minWarningSOC) {
        enqueueAlert(id, "LOW_SOC",
                     "Critical Low SOC (" + formatMetric(battery->getSOC()) + "%) - Immediate charging required",
                     "Critical");
    } else if (battery->getSOC() < t.minHealthySOC) {
        enqueueAlert(id, "LOW_SOC",
                     "Low SOC (" + formatMetric(battery->getSOC()) + "%) below " + formatMetric(t.minHealthySOC) + "% threshold",
                     "Warning");
    }

    // 2. Low SOH check
    if (battery->getSOH() < t.minWarningSOH) {
        enqueueAlert(id, "LOW_SOH",
                     "Critical Low SOH (" + formatMetric(battery->getSOH()) + "%) - Pack degradation below " + formatMetric(t.minWarningSOH) + "%",
                     "Critical");
    } else if (battery->getSOH() < t.minHealthySOH) {
        enqueueAlert(id, "LOW_SOH",
                     "SOH (" + formatMetric(battery->getSOH()) + "%) entered Warning band (< " + formatMetric(t.minHealthySOH) + "%)",
                     "Warning");
    }

    // 3. High Temperature check
    if (battery->getTemperature() > t.maxWarningTemp) {
        enqueueAlert(id, "HIGH_TEMP",
                     "High Temperature (" + formatMetric(battery->getTemperature()) + " C) - Thermal derating active",
                     "Critical");
    } else if (battery->getTemperature() > t.maxHealthyTemp) {
        enqueueAlert(id, "HIGH_TEMP",
                     "Elevated pack temperature (" + formatMetric(battery->getTemperature()) + " C) above " + formatMetric(t.maxHealthyTemp) + " C",
                     "Warning");
    }

    // 4. Abnormal Voltage check
    double nomV = battery->getNominalVoltage();
    double voltDevPct = (nomV > 0.0)
        ? (std::fabs(battery->getVoltage() - nomV) / nomV) * 100.0
        : 0.0;
    if (voltDevPct > (t.voltageTolerancePct * 1.5)) {
        enqueueAlert(id, "ABNORMAL_VOLTAGE",
                     "Critical voltage deviation (" + formatMetric(battery->getVoltage()) + " V vs " + formatMetric(nomV) + " V nominal)",
                     "Critical");
    } else if (voltDevPct > t.voltageTolerancePct) {
        enqueueAlert(id, "ABNORMAL_VOLTAGE",
                     "Voltage outside nominal tolerance (" + formatMetric(battery->getVoltage()) + " V)",
                     "Warning");
    }

    processQueue();
    return static_cast<int>(alertHistory.size() - beforeCount);
}

int AlertManager::evaluateAll(const std::vector<const Battery*>& batteries, const HealthThresholds& thresholds) {
    int totalGenerated = 0;
    for (const Battery* b : batteries) {
        totalGenerated += evaluateBattery(b, thresholds);
    }
    return totalGenerated;
}

void AlertManager::addLoadedAlert(const AlertRecord& alert) {
    alertHistory.push_back(alert);
    if (alert.alertId.size() > 4 && alert.alertId.substr(0, 4) == "ALT-") {
        try {
            int num = std::stoi(alert.alertId.substr(4));
            if (num >= nextAlertNumber) {
                nextAlertNumber = num + 1;
            }
        } catch (...) {
            // Ignore non-numeric suffix
        }
    }
}

bool AlertManager::acknowledgeAlert(const std::string& alertId) {
    for (size_t i = 0; i < alertHistory.size(); ++i) {
        if (alertHistory[i].alertId == alertId) {
            alertHistory[i].acknowledged = true;
            return true;
        }
    }
    return false;
}

int AlertManager::clearAcknowledged() {
    int removed = 0;
    std::vector<AlertRecord> remaining;
    for (const AlertRecord& a : alertHistory) {
        if (a.acknowledged) {
            ++removed;
        } else {
            remaining.push_back(a);
        }
    }
    alertHistory = remaining;
    return removed;
}

const AlertRecord* AlertManager::getLatestActiveAlertPtr() const {
    // Search backwards for latest unacknowledged alert
    for (std::vector<AlertRecord>::const_reverse_iterator it = alertHistory.rbegin();
         it != alertHistory.rend(); ++it) {
        if (!it->acknowledged) {
            return &(*it);
        }
    }
    return nullptr;
}

std::vector<AlertRecord> AlertManager::getAllAlerts(const std::string& severityFilter) const {
    std::vector<AlertRecord> result;
    for (const AlertRecord& a : alertHistory) {
        if (severityFilter.empty() || a.severity == severityFilter) {
            result.push_back(a);
        }
    }
    std::reverse(result.begin(), result.end());
    return result;
}

int AlertManager::getActiveAlertCount() const {
    int count = 0;
    for (const AlertRecord& a : alertHistory) {
        if (!a.acknowledged) {
            ++count;
        }
    }
    return count;
}

void AlertManager::clearAll() {
    while (!pendingQueue.empty()) {
        pendingQueue.pop();
    }
    alertHistory.clear();
    activeAlertKeys.clear();
}
