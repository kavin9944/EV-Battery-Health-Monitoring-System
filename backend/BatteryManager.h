#ifndef BATTERY_MANAGER_H
#define BATTERY_MANAGER_H

#include <vector>
#include <map>
#include <set>
#include <stack>
#include <string>
#include "Battery.h"
#include "BatteryAnalyzer.h"
#include "BatteryMonitor.h"
#include "AlertManager.h"
#include "Common.h"

// Syllabus Concept: Function Pointer typedef
typedef bool (*BatterySortFn)(const Battery*, const Battery*);

/**
 * Core orchestrator for EV Battery CRUD, dynamic pointer-table memory management,
 * sorting, searching, simulation, and fleet KPI aggregation.
 */
class BatteryManager {
private:
    // Syllabus Concept: Pointer to Pointer (Dynamic Array of Battery* Pointers)
    Battery** batteryTable;
    int count;
    int tableCapacity;

    std::map<std::string, int> idIndexMap;
    std::set<std::string> uniqueIds;
    std::stack<Battery> undoStack;
    std::vector<SimulationRecord> simulationHistory;
    int nextSimNum;

    HealthThresholds thresholds;
    BatteryAnalyzer analyzer;
    BatteryMonitor monitor;
    AlertManager alertManager;

    void resizeTable(int newCapacity);
    void rebuildIndexMap();
    void clearAllBatteries();

public:
    BatteryManager();
    ~BatteryManager();

    // Disable accidental shallow copy of dynamic pointer table
    BatteryManager(const BatteryManager&) = delete;
    BatteryManager& operator=(const BatteryManager&) = delete;

    // CRUD Operations
    void addBattery(const Battery& battery, bool recordMonitor = true);
    void addLoadedBattery(const Battery& battery);
    bool updateBattery(const std::string& id,
                       const std::string& name,
                       const std::string& chemistry,
                       double voltage,
                       double temperature,
                       double capacity,
                       int cycleCount,
                       double soc);
    bool deleteBattery(const std::string& id);
    bool undoLastDelete();

    // Pointer-returning lookup (returns nullptr if not found)
    Battery* findBatteryPtr(const std::string& id);
    const Battery* findBatteryPtr(const std::string& id) const;

    // Accessors
    std::vector<const Battery*> getAllBatteries() const;
    int getCount() const { return count; }

    // Syllabus Concept: Function Overloading
    std::vector<const Battery*> searchBatteries(const std::string& query) const;
    std::vector<const Battery*> searchBatteries(const std::string& statusFilter, double minSOH) const;

    // Sorting using Function Pointers & std::sort
    std::vector<const Battery*> getSortedBatteries(BatterySortFn comparator) const;
    static bool compareBySohAsc(const Battery* a, const Battery* b);
    static bool compareBySohDesc(const Battery* a, const Battery* b);
    static bool compareByVoltageDesc(const Battery* a, const Battery* b);
    static bool compareBySocAsc(const Battery* a, const Battery* b);

    // Min/Max using std::min_element and std::max_element
    const Battery* getLowestHealthBatteryPtr() const;
    const Battery* getHighestHealthBatteryPtr() const;

    // Dashboard KPIs
    BatterySummary getSummary() const;

    // Health Analysis
    AnalysisResult analyzeBattery(const std::string& id) const;

    // Simulation (clearly marked as simulated data)
    SimulationRecord runSimulation(const std::string& id,
                                   const std::string& mode,
                                   double startSoc,
                                   int cycles,
                                   std::vector<SimulationStep>& outSteps,
                                   bool applyToBattery = true);
    void addLoadedSimulation(const SimulationRecord& rec);
    const std::vector<SimulationRecord>& getSimulationHistory() const { return simulationHistory; }

    // Thresholds & Sub-managers
    void setThresholds(const HealthThresholds& newThresholds);
    const HealthThresholds& getThresholds() const { return thresholds; }
    BatteryMonitor& getMonitor() { return monitor; }
    const BatteryMonitor& getMonitor() const { return monitor; }
    AlertManager& getAlertManager() { return alertManager; }
    const AlertManager& getAlertManager() const { return alertManager; }
    const BatteryAnalyzer& getAnalyzer() const { return analyzer; }

    friend class ReportGenerator;
};

#endif // BATTERY_MANAGER_H
