#include <iostream>
#include <fstream>
#include <cassert>
#include <cmath>
#include <string>
#include "../backend/Battery.h"
#include "../backend/BatteryAnalyzer.h"
#include "../backend/BatteryMonitor.h"
#include "../backend/AlertManager.h"
#include "../backend/BatteryManager.h"
#include "../backend/FileManager.h"
#include "../backend/ReportGenerator.h"
#include "../backend/Exceptions.h"

static int testsPassed = 0;
static int testsFailed = 0;

#define RUN_TEST(name, fn) \
    do { \
        try { \
            fn(); \
            std::cout << "[PASS] " << name << "\n"; \
            ++testsPassed; \
        } catch (const std::exception& ex) { \
            std::cerr << "[FAIL] " << name << " -> " << ex.what() << "\n"; \
            ++testsFailed; \
        } catch (...) { \
            std::cerr << "[FAIL] " << name << " -> Unknown exception\n"; \
            ++testsFailed; \
        } \
    } while (0)

void testAddBatteryAndPolymorphism() {
    int before = Battery::getTotalInstances();
    {
        BatteryManager mgr;
        Battery b1("T-101", "Test Pack 400V", "NMC", 400.0, 395.0, 27.0, 80.0, 76.0, 120, 85.0);
        Battery b2("T-102", "Test Pack 800V", "NMC", 800.0, 790.0, 39.0, 93.0, 90.0, 50, 80.0);

        mgr.addBattery(b1);
        mgr.addBattery(b2);
        assert(mgr.getCount() == 2);

        const Battery* p1 = mgr.findBatteryPtr("T-101");
        const Battery* p2 = mgr.findBatteryPtr("T-102");
        assert(p1 != nullptr && p2 != nullptr);
        assert(p1->getArchitectureName() == "Standard 400V EV Pack");
        assert(p2->getArchitectureName() == "High-Voltage 800V EV Pack");
        // 800V pack has 38C healthy max temp, so 39C triggers Warning
        assert(p2->getStatus() == "Warning");
    }
    // Verify zero memory leaks via static instance counter
    assert(Battery::getTotalInstances() == before);
}

void testSearchAndSortBattery() {
    BatteryManager mgr;
    mgr.addBattery(Battery("T-201", "Alpha Pack", "LFP", 400.0, 398.0, 25.0, 60.0, 58.0, 100, 90.0));
    mgr.addBattery(Battery("T-202", "Beta Pack", "NCA", 400.0, 360.0, 42.0, 100.0, 75.0, 500, 45.0));

    std::vector<const Battery*> found = mgr.searchBatteries("Beta");
    assert(found.size() == 1);
    assert(found[0]->getId() == "T-202");

    std::vector<const Battery*> sortedAsc = mgr.getSortedBatteries(BatteryManager::compareBySohAsc);
    assert(sortedAsc.size() == 2);
    assert(sortedAsc[0]->getId() == "T-202"); // 75% < 96.67%

    const Battery* lowest = mgr.getLowestHealthBatteryPtr();
    const Battery* highest = mgr.getHighestHealthBatteryPtr();
    assert(lowest->getId() == "T-202");
    assert(highest->getId() == "T-201");
}

void testUpdateBattery() {
    BatteryManager mgr;
    mgr.addBattery(Battery("T-301", "Gamma Pack", "NMC", 400.0, 395.0, 26.0, 100.0, 95.0, 100, 80.0));
    mgr.updateBattery("T-301", "Gamma Pack Rev2", "NMC", 340.0, 49.0, 65.0, 900, 15.0);

    const Battery* updated = mgr.findBatteryPtr("T-301");
    assert(updated != nullptr);
    assert(updated->getName() == "Gamma Pack Rev2");
    assert(std::fabs(updated->getSOH() - 65.0) < 0.01);
    assert(updated->getStatus() == "Critical");
}

void testDeleteAndUndoBattery() {
    BatteryManager mgr;
    mgr.addBattery(Battery("T-401", "Delta Pack", "NMC", 400.0, 395.0, 25.0, 80.0, 78.0, 40, 88.0));
    assert(mgr.getCount() == 1);

    bool deleted = mgr.deleteBattery("T-401");
    assert(deleted);
    assert(mgr.getCount() == 0);
    assert(mgr.findBatteryPtr("T-401") == nullptr);

    bool undone = mgr.undoLastDelete();
    assert(undone);
    assert(mgr.getCount() == 1);
    assert(mgr.findBatteryPtr("T-401") != nullptr);
}

void testCalculateSocSohAndAnalysis() {
    BatteryManager mgr;
    mgr.addBattery(Battery("T-501", "Analysis Pack", "NCA", 400.0, 396.0, 28.0, 100.0, 92.0, 200, 77.0));
    AnalysisResult res = mgr.analyzeBattery("T-501");

    assert(std::fabs(res.soc - 77.0) < 0.01);
    assert(std::fabs(res.soh - 92.0) < 0.01);
    assert(res.classification == "Healthy");
    assert(res.condition == "Optimal");
    assert(!res.recommendations.empty());

    double metrics[4] = {92.0, 77.0, 94.0, 96.0};
    double score = mgr.getAnalyzer().computeCompositeScore(&metrics);
    assert(score > 80.0 && score <= 100.0);
}

void testClassificationRules() {
    BatteryMonitor mon;
    HealthThresholds t;

    assert(mon.evaluateReading(400.0, 400.0, 28.0, 80.0, 95.0, t) == "Healthy");
    assert(mon.evaluateReading(400.0, 400.0, 42.0, 80.0, 95.0, t) == "Warning");
    assert(mon.evaluateReading(400.0, 400.0, 50.0, 80.0, 95.0, t) == "Critical");
    assert(mon.evaluateReading(320.0, 400.0, 25.0, 80.0, 95.0, t) == "Critical");
}

void testAlertGeneration() {
    BatteryManager mgr;
    mgr.addBattery(Battery("T-601", "Alert Pack", "NMC", 400.0, 330.0, 50.0, 100.0, 65.0, 1100, 15.0));

    std::vector<AlertRecord> alerts = mgr.getAlertManager().getAllAlerts();
    assert(alerts.size() >= 3); // Low SOC, Low SOH, High Temp, Abnormal Voltage
    const AlertRecord* latest = mgr.getAlertManager().getLatestActiveAlertPtr();
    assert(latest != nullptr);
    assert(mgr.getAlertManager().acknowledgeAlert(latest->alertId));
}

void testCsvReadAndWrite() {
    const std::string testDir = "tests/tmp_data";
    // Ensure directory exists via system mkdir if needed, or write directly to tests/
    BatteryManager mgr1;
    mgr1.addBattery(Battery("CSV-1", "CSV Pack One", "LFP", 400.0, 392.0, 29.0, 60.0, 57.0, 150, 75.0));

    FileManager fm("tests");
    fm.saveBatteries(mgr1);
    fm.saveMonitoringHistory(mgr1);
    fm.saveAlerts(mgr1);
    fm.saveSimulationHistory(mgr1);

    BatteryManager mgr2;
    int loaded = fm.loadBatteries(mgr2);
    assert(loaded == 1);
    const Battery* b = mgr2.findBatteryPtr("CSV-1");
    assert(b != nullptr);
    assert(b->getName() == "CSV Pack One");
    assert(std::fabs(b->getSOH() - 95.0) < 0.1);
}

void testSimulation() {
    BatteryManager mgr;
    mgr.addBattery(Battery("SIM-1", "Sim Pack", "NMC", 400.0, 380.0, 26.0, 80.0, 78.0, 100, 40.0));

    std::vector<SimulationStep> steps;
    SimulationRecord rec = mgr.runSimulation("SIM-1", "Charge", 40.0, 5, steps, true);
    assert(steps.size() == 5);
    assert(rec.endSoc > 40.0);
    assert(mgr.findBatteryPtr("SIM-1")->getCycleCount() == 105);
}

void testInvalidInputException() {
    bool caught = false;
    try {
        Battery bad("", "No ID", "NMC", 400.0, 390.0, 25.0, 75.0, 70.0, 10, 50.0);
    } catch (const InvalidInputException&) {
        caught = true;
    }
    assert(caught);

    bool caughtSoc = false;
    try {
        Battery badSoc("B-999", "Bad SOC", "NMC", 400.0, 390.0, 25.0, 75.0, 70.0, 10, 145.0);
    } catch (const InvalidInputException&) {
        caughtSoc = true;
    }
    assert(caughtSoc);
}

void testMissingFileException() {
    FileManager fm("tests/non_existent_folder_xyz");
    BatteryManager mgr;
    bool caught = false;
    try {
        fm.loadBatteries(mgr);
    } catch (const FileOperationException&) {
        caught = true;
    }
    assert(caught);
}

void testCorruptedCsvException() {
    std::ofstream badCsv("tests/batteries.csv");
    badCsv << "id,name,chemistry,nominalVoltage,voltage,temperature,nominalCapacity,capacity,cycleCount,soc,soh,status,lastUpdated\n";
    badCsv << "BAD-1,Corrupt Pack,NMC,NOT_A_NUMBER,390,25,80,75,10,50,93,Healthy,2026-01-01\n";
    badCsv.close();

    FileManager fm("tests");
    BatteryManager mgr;
    bool caught = false;
    try {
        fm.loadBatteries(mgr);
    } catch (const CorruptedRecordException&) {
        caught = true;
    }
    assert(caught);
}

int main() {
    std::cout << "=========================================================\n";
    std::cout << " EV Battery Health Monitoring System - C++17 Unit Tests\n";
    std::cout << "=========================================================\n";

    RUN_TEST("1. Add Battery & Polymorphism", testAddBatteryAndPolymorphism);
    RUN_TEST("2. Search & Sort Batteries", testSearchAndSortBattery);
    RUN_TEST("3. Update Battery", testUpdateBattery);
    RUN_TEST("4. Delete & Undo Battery (std::stack)", testDeleteAndUndoBattery);
    RUN_TEST("5. SOC/SOH Calculation & Analysis", testCalculateSocSohAndAnalysis);
    RUN_TEST("6. Battery Classification Rules", testClassificationRules);
    RUN_TEST("7. Alert Generation & Queue Processing", testAlertGeneration);
    RUN_TEST("8. CSV Reading and Writing", testCsvReadAndWrite);
    RUN_TEST("9. Charge/Discharge Simulation", testSimulation);
    RUN_TEST("10. Invalid Input Exception", testInvalidInputException);
    RUN_TEST("11. Missing File Exception", testMissingFileException);
    RUN_TEST("12. Corrupted CSV Record Exception", testCorruptedCsvException);

    std::cout << "---------------------------------------------------------\n";
    std::cout << "Total Passed: " << testsPassed << " | Failed: " << testsFailed << "\n";
    std::cout << "=========================================================\n";
    return (testsFailed == 0) ? 0 : 1;
}
