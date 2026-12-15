#include "ReportGenerator.h"
#include "Exceptions.h"
#include <fstream>
#include <sstream>
#include <iomanip>

std::string ReportGenerator::generateFleetReport(const BatteryManager& manager) const {
    std::ostringstream out;
    BatterySummary summary = manager.getSummary();
    std::vector<const Battery*> batteries = manager.getAllBatteries();
    std::vector<AlertRecord> alerts = manager.getAlertManager().getAllAlerts();
    std::vector<MonitoringRecord> history = manager.getMonitor().getHistory();

    out << "====================================================================\n";
    out << "           EV BATTERY HEALTH MONITORING SYSTEM - FLEET REPORT       \n";
    out << "====================================================================\n";
    out << "Generated At      : " << getCurrentTimestamp() << "\n";
    out << "Engine            : C++17 Standard Library Engine\n";
    out << "Live Battery Objs : " << Battery::getTotalInstances() << "\n";
    out << "Note              : Rule-based educational diagnostics (not lab-grade)\n\n";

    out << "--- 1. OVERALL FLEET SUMMARY ---------------------------------------\n";
    out << std::fixed << std::setprecision(2);
    out << "Total Packs       : " << summary.totalBatteries << "\n";
    out << "Healthy           : " << summary.healthyCount << "\n";
    out << "Warning           : " << summary.warningCount << "\n";
    out << "Critical          : " << summary.criticalCount << "\n";
    out << "Average SOH       : " << summary.avgSOH << " %\n";
    out << "Average SOC       : " << summary.avgSOC << " %\n";
    out << "Average Voltage   : " << summary.avgVoltage << " V\n";
    out << "Average Temp      : " << summary.avgTemperature << " C\n\n";

    const Battery* lowest = manager.getLowestHealthBatteryPtr();
    const Battery* highest = manager.getHighestHealthBatteryPtr();
    if (lowest != nullptr && highest != nullptr) {
        out << "Highest SOH Pack  : " << highest->id << " (" << highest->name << ") - " << highest->soh << "%\n";
        out << "Lowest SOH Pack   : " << lowest->id << " (" << lowest->name << ") - " << lowest->soh << "%\n\n";
    }

    out << "--- 2. BATTERY PACK INVENTORY --------------------------------------\n";
    out << std::left
        << std::setw(12) << "ID"
        << std::setw(24) << "Name"
        << std::setw(6)  << "Chem"
        << std::setw(9)  << "Volt(V)"
        << std::setw(8)  << "Temp(C)"
        << std::setw(8)  << "SOC(%)"
        << std::setw(8)  << "SOH(%)"
        << std::setw(10) << "Status" << "\n";
    out << std::string(85, '-') << "\n";

    for (const Battery* b : batteries) {
        // Direct access to protected members via friend class relationship
        out << std::left
            << std::setw(12) << b->id
            << std::setw(24) << b->name.substr(0, 22)
            << std::setw(6)  << b->chemistry
            << std::setw(9)  << std::fixed << std::setprecision(1) << b->voltage
            << std::setw(8)  << b->temperature
            << std::setw(8)  << b->soc
            << std::setw(8)  << b->soh
            << std::setw(10) << b->status << "\n";
    }
    out << "\n";

    out << "--- 3. ALERT HISTORY (" << alerts.size() << " total) ----------------------------------\n";
    if (alerts.empty()) {
        out << "No alerts recorded.\n";
    } else {
        size_t limit = alerts.size() > 15 ? 15 : alerts.size();
        for (size_t i = 0; i < limit; ++i) {
            const AlertRecord& a = alerts[i];
            out << "[" << a.alertId << "] [" << a.severity << "] "
                << a.batteryId << " - " << a.message
                << (a.acknowledged ? " (ACK)" : " (ACTIVE)")
                << " @ " << a.timestamp << "\n";
        }
    }
    out << "\n";

    out << "--- 4. RECENT MONITORING HISTORY (" << history.size() << " records) ---------------------\n";
    if (history.empty()) {
        out << "No monitoring snapshots recorded.\n";
    } else {
        size_t limit = history.size() > 12 ? 12 : history.size();
        for (size_t i = 0; i < limit; ++i) {
            const MonitoringRecord& r = history[i];
            out << r.recordId << " | " << r.batteryId
                << " | V=" << r.voltage << "V | T=" << r.temperature
                << "C | SOC=" << r.soc << "% | SOH=" << r.soh
                << "% | " << r.status << " | " << r.timestamp << "\n";
        }
    }
    out << "====================================================================\n";

    return out.str();
}

std::string ReportGenerator::generateBatteryReport(const BatteryManager& manager, const std::string& batteryId) const {
    const Battery* b = manager.findBatteryPtr(batteryId);
    if (b == nullptr) {
        throw BatteryNotFoundException(batteryId);
    }

    AnalysisResult analysis = manager.analyzeBattery(batteryId);
    std::vector<MonitoringRecord> history = manager.getMonitor().getHistory(batteryId);
    std::vector<AlertRecord> allAlerts = manager.getAlertManager().getAllAlerts();

    std::ostringstream out;
    out << "====================================================================\n";
    out << "          EV BATTERY DIAGNOSTIC REPORT: " << b->id << "\n";
    out << "====================================================================\n";
    out << "Generated At      : " << getCurrentTimestamp() << "\n";
    out << "Battery Name      : " << b->name << "\n";
    out << "Architecture      : " << b->getArchitectureName() << "\n";
    out << "Chemistry         : " << b->chemistry << "\n";
    out << std::fixed << std::setprecision(2);
    out << "Nominal Voltage   : " << b->nominalVoltage << " V\n";
    out << "Measured Voltage  : " << b->voltage << " V (Deviation: " << analysis.voltageDeviationPct << "%)\n";
    out << "Temperature       : " << b->temperature << " C\n";
    out << "Nominal Capacity  : " << b->nominalCapacity << " kWh\n";
    out << "Usable Capacity   : " << b->capacity << " kWh\n";
    out << "Cycle Count       : " << b->cycleCount << "\n";
    out << "State of Charge   : " << b->soc << " %\n";
    out << "State of Health   : " << b->soh << " %\n";
    out << "Classification    : " << analysis.classification << "\n";
    out << "Condition Grade   : " << analysis.condition << "\n";
    out << "Last Updated      : " << b->lastUpdated << "\n\n";

    out << "--- RECOMMENDATIONS ------------------------------------------------\n";
    for (size_t i = 0; i < analysis.recommendations.size(); ++i) {
        out << (i + 1) << ". " << analysis.recommendations[i] << "\n";
    }
    out << "Disclaimer: " << analysis.disclaimer << "\n\n";

    out << "--- PACK ALERTS ----------------------------------------------------\n";
    int alertCount = 0;
    for (const AlertRecord& a : allAlerts) {
        if (a.batteryId == batteryId) {
            out << "[" << a.alertId << "] [" << a.severity << "] " << a.message
                << " (" << a.timestamp << ")\n";
            ++alertCount;
        }
    }
    if (alertCount == 0) {
        out << "No alerts for this battery pack.\n";
    }
    out << "\n";

    out << "--- PACK MONITORING HISTORY ----------------------------------------\n";
    if (history.empty()) {
        out << "No monitoring snapshots recorded for this pack.\n";
    } else {
        for (const MonitoringRecord& r : history) {
            out << r.recordId << " | V=" << r.voltage << "V | T=" << r.temperature
                << "C | SOC=" << r.soc << "% | SOH=" << r.soh << "% | " << r.status
                << " | " << r.timestamp << "\n";
        }
    }
    out << "====================================================================\n";
    return out.str();
}

void ReportGenerator::saveReportToFile(const std::string& filePath, const std::string& content) const {
    std::ofstream outFile(filePath.c_str());
    if (!outFile.is_open()) {
        throw FileOperationException("Unable to save report file: " + filePath);
    }
    outFile << content;
    outFile.close();
}
