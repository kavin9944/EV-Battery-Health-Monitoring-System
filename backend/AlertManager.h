#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include <vector>
#include <queue>
#include <set>
#include <string>
#include "Battery.h"
#include "Common.h"

/**
 * Syllabus Concept: STL queue, vector, set, static member.
 * Evaluates battery telemetry against thresholds, queues new alerts,
 * processes them into alertHistory, and supports acknowledgment.
 */
class AlertManager {
private:
    std::queue<AlertRecord> pendingQueue;
    std::vector<AlertRecord> alertHistory;
    std::set<std::string> activeAlertKeys;
    static int nextAlertNumber;

    void enqueueAlert(const std::string& batteryId,
                      const std::string& alertType,
                      const std::string& message,
                      const std::string& severity);
    void processQueue();

public:
    AlertManager();

    // Evaluates a Battery* and generates any triggered alerts
    int evaluateBattery(const Battery* battery, const HealthThresholds& thresholds);

    // Evaluates all batteries in a vector
    int evaluateAll(const std::vector<const Battery*>& batteries, const HealthThresholds& thresholds);

    // Loads an alert from CSV
    void addLoadedAlert(const AlertRecord& alert);

    // Acknowledges an alert by ID; returns true if found
    bool acknowledgeAlert(const std::string& alertId);

    // Clears all acknowledged alerts
    int clearAcknowledged();

    // Safely returns pointer to latest unacknowledged alert, or nullptr if none
    const AlertRecord* getLatestActiveAlertPtr() const;

    std::vector<AlertRecord> getAllAlerts(const std::string& severityFilter = "") const;
    int getActiveAlertCount() const;
    void clearAll();
};

#endif // ALERT_MANAGER_H
