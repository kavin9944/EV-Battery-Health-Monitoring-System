#include "BatteryManager.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

BatteryManager::BatteryManager()
    : batteryTable(nullptr),
      count(0),
      tableCapacity(8),
      nextSimNum(3001),
      thresholds(),
      analyzer(thresholds),
      monitor(),
      alertManager() {
    // Allocate initial array of Battery* pointers
    batteryTable = new Battery*[tableCapacity];
    for (int i = 0; i < tableCapacity; ++i) {
        batteryTable[i] = nullptr;
    }
}

BatteryManager::~BatteryManager() {
    clearAllBatteries();
    delete[] batteryTable;
    batteryTable = nullptr; // Dangling pointer prevention
}

void BatteryManager::clearAllBatteries() {
    for (int i = 0; i < count; ++i) {
        delete batteryTable[i];
        batteryTable[i] = nullptr; // Dangling pointer prevention
    }
    count = 0;
    idIndexMap.clear();
    uniqueIds.clear();
}

void BatteryManager::resizeTable(int newCapacity) {
    if (newCapacity <= tableCapacity) {
        return;
    }
    Battery** newTable = new Battery*[newCapacity];
    for (int i = 0; i < newCapacity; ++i) {
        newTable[i] = (i < count) ? batteryTable[i] : nullptr;
    }
    delete[] batteryTable;
    batteryTable = newTable;
    tableCapacity = newCapacity;
}

void BatteryManager::rebuildIndexMap() {
    idIndexMap.clear();
    uniqueIds.clear();
    for (int i = 0; i < count; ++i) {
        if (batteryTable[i] != nullptr) {
            idIndexMap[batteryTable[i]->getId()] = i;
            uniqueIds.insert(batteryTable[i]->getId());
        }
    }
}

void BatteryManager::addBattery(const Battery& battery, bool recordMonitor) {
    if (uniqueIds.find(battery.getId()) != uniqueIds.end()) {
        throw InvalidInputException("Battery ID already exists: " + battery.getId());
    }
    if (count >= tableCapacity) {
        resizeTable(tableCapacity * 2);
    }

    // Polymorphic instantiation: 800V+ nominal packs use HighVoltageBattery
    Battery* newPtr = nullptr;
    if (battery.getNominalVoltage() >= 750.0) {
        newPtr = new HighVoltageBattery(
            battery.getId(), battery.getName(), battery.getChemistry(),
            battery.getNominalVoltage(), battery.getVoltage(), battery.getTemperature(),
            battery.getNominalCapacity(), battery.getCapacity(), battery.getCycleCount(),
            battery.getSOC(), battery.getLastUpdated()
        );
    } else {
        newPtr = new Battery(battery);
    }

    newPtr->refreshMetrics(thresholds);
    batteryTable[count] = newPtr;
    idIndexMap[newPtr->getId()] = count;
    uniqueIds.insert(newPtr->getId());
    ++count;

    if (recordMonitor) {
        monitor.recordSnapshot(newPtr, thresholds);
    }
    alertManager.evaluateBattery(newPtr, thresholds);
}

void BatteryManager::addLoadedBattery(const Battery& battery) {
    if (uniqueIds.find(battery.getId()) != uniqueIds.end()) {
        return;
    }
    if (count >= tableCapacity) {
        resizeTable(tableCapacity * 2);
    }
    Battery* newPtr = nullptr;
    if (battery.getNominalVoltage() >= 750.0) {
        newPtr = new HighVoltageBattery(
            battery.getId(), battery.getName(), battery.getChemistry(),
            battery.getNominalVoltage(), battery.getVoltage(), battery.getTemperature(),
            battery.getNominalCapacity(), battery.getCapacity(), battery.getCycleCount(),
            battery.getSOC(), battery.getLastUpdated()
        );
    } else {
        newPtr = new Battery(battery);
    }
    newPtr->setSOH(newPtr->calculateSOH());
    newPtr->setStatus(newPtr->classifyStatus(thresholds));

    batteryTable[count] = newPtr;
    idIndexMap[newPtr->getId()] = count;
    uniqueIds.insert(newPtr->getId());
    ++count;
}

Battery* BatteryManager::findBatteryPtr(const std::string& id) {
    std::map<std::string, int>::const_iterator it = idIndexMap.find(id);
    if (it == idIndexMap.end()) {
        return nullptr;
    }
    int idx = it->second;
    if (idx < 0 || idx >= count) {
        return nullptr;
    }
    return batteryTable[idx];
}

const Battery* BatteryManager::findBatteryPtr(const std::string& id) const {
    std::map<std::string, int>::const_iterator it = idIndexMap.find(id);
    if (it == idIndexMap.end()) {
        return nullptr;
    }
    int idx = it->second;
    if (idx < 0 || idx >= count) {
        return nullptr;
    }
    return batteryTable[idx];
}

bool BatteryManager::updateBattery(const std::string& id,
                                   const std::string& name,
                                   const std::string& chemistry,
                                   double voltage,
                                   double temperature,
                                   double capacity,
                                   int cycleCount,
                                   double soc) {
    Battery* target = findBatteryPtr(id);
    if (target == nullptr) {
        throw BatteryNotFoundException(id);
    }

    // Save snapshot before mutation for basic exception safety
    Battery backup(*target);
    try {
        target->setName(name);
        target->setChemistry(chemistry);
        target->setVoltage(voltage);
        target->setTemperature(temperature);
        target->setCapacity(capacity);
        target->setCycleCount(cycleCount);
        target->setSOC(soc);
        target->refreshMetrics(thresholds);
    } catch (...) {
        *target = backup;
        throw; // Syllabus Concept: Rethrowing exception after rollback
    }

    monitor.recordSnapshot(target, thresholds);
    alertManager.evaluateBattery(target, thresholds);
    return true;
}

bool BatteryManager::deleteBattery(const std::string& id) {
    std::map<std::string, int>::const_iterator it = idIndexMap.find(id);
    if (it == idIndexMap.end()) {
        return false;
    }
    int idx = it->second;
    undoStack.push(*batteryTable[idx]);

    delete batteryTable[idx];
    batteryTable[idx] = nullptr;

    // Shift remaining pointers left
    for (int i = idx; i < count - 1; ++i) {
        batteryTable[i] = batteryTable[i + 1];
    }
    batteryTable[count - 1] = nullptr;
    --count;

    rebuildIndexMap();
    return true;
}

bool BatteryManager::undoLastDelete() {
    if (undoStack.empty()) {
        return false;
    }
    Battery restored = undoStack.top();
    undoStack.pop();
    if (uniqueIds.find(restored.getId()) != uniqueIds.end()) {
        return false;
    }
    addBattery(restored, false);
    return true;
}

std::vector<const Battery*> BatteryManager::getAllBatteries() const {
    std::vector<const Battery*> list;
    list.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        if (batteryTable[i] != nullptr) {
            list.push_back(batteryTable[i]);
        }
    }
    return list;
}

static std::string toLowerStr(const std::string& s) {
    std::string res = s;
    for (size_t i = 0; i < res.size(); ++i) {
        res[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(res[i])));
    }
    return res;
}

std::vector<const Battery*> BatteryManager::searchBatteries(const std::string& query) const {
    std::vector<const Battery*> results;
    std::string q = toLowerStr(query);
    for (int i = 0; i < count; ++i) {
        const Battery* b = batteryTable[i];
        if (b == nullptr) continue;
        if (q.empty() ||
            toLowerStr(b->getId()).find(q) != std::string::npos ||
            toLowerStr(b->getName()).find(q) != std::string::npos ||
            toLowerStr(b->getChemistry()).find(q) != std::string::npos) {
            results.push_back(b);
        }
    }
    return results;
}

std::vector<const Battery*> BatteryManager::searchBatteries(const std::string& statusFilter, double minSOH) const {
    std::vector<const Battery*> results;
    for (int i = 0; i < count; ++i) {
        const Battery* b = batteryTable[i];
        if (b == nullptr) continue;
        bool statusMatch = statusFilter.empty() || statusFilter == "All" || b->getStatus() == statusFilter;
        if (statusMatch && b->getSOH() >= minSOH) {
            results.push_back(b);
        }
    }
    return results;
}

bool BatteryManager::compareBySohAsc(const Battery* a, const Battery* b) {
    return a->getSOH() < b->getSOH();
}

bool BatteryManager::compareBySohDesc(const Battery* a, const Battery* b) {
    return a->getSOH() > b->getSOH();
}

bool BatteryManager::compareByVoltageDesc(const Battery* a, const Battery* b) {
    return a->getVoltage() > b->getVoltage();
}

bool BatteryManager::compareBySocAsc(const Battery* a, const Battery* b) {
    return a->getSOC() < b->getSOC();
}

std::vector<const Battery*> BatteryManager::getSortedBatteries(BatterySortFn comparator) const {
    std::vector<const Battery*> list = getAllBatteries();
    if (comparator != nullptr) {
        std::sort(list.begin(), list.end(), comparator);
    }
    return list;
}

const Battery* BatteryManager::getLowestHealthBatteryPtr() const {
    if (count == 0) return nullptr;
    std::vector<const Battery*> list = getAllBatteries();
    std::vector<const Battery*>::const_iterator minIt =
        std::min_element(list.begin(), list.end(), compareBySohAsc);
    return (minIt != list.end()) ? *minIt : nullptr;
}

const Battery* BatteryManager::getHighestHealthBatteryPtr() const {
    if (count == 0) return nullptr;
    std::vector<const Battery*> list = getAllBatteries();
    std::vector<const Battery*>::const_iterator maxIt =
        std::max_element(list.begin(), list.end(), compareBySohAsc);
    return (maxIt != list.end()) ? *maxIt : nullptr;
}

BatterySummary BatteryManager::getSummary() const {
    BatterySummary s;
    s.totalBatteries = count;
    s.healthyCount = 0;
    s.warningCount = 0;
    s.criticalCount = 0;
    s.avgSOH = 0.0;
    s.avgSOC = 0.0;
    s.avgVoltage = 0.0;
    s.avgTemperature = 0.0;

    if (count == 0) {
        return s;
    }

    std::vector<Battery> valueCopies;
    valueCopies.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        const Battery* b = batteryTable[i];
        valueCopies.push_back(*b);
        if (b->getStatus() == "Healthy") ++s.healthyCount;
        else if (b->getStatus() == "Warning") ++s.warningCount;
        else ++s.criticalCount;
    }

    // Syllabus Concept: Function Template + Function Pointers
    s.avgSOH = computeAverage<Battery>(valueCopies, BatteryAnalyzer::extractSOH);
    s.avgSOC = computeAverage<Battery>(valueCopies, BatteryAnalyzer::extractSOC);
    s.avgVoltage = computeAverage<Battery>(valueCopies, BatteryAnalyzer::extractVoltage);
    s.avgTemperature = computeAverage<Battery>(valueCopies, BatteryAnalyzer::extractTemperature);
    return s;
}

AnalysisResult BatteryManager::analyzeBattery(const std::string& id) const {
    const Battery* b = findBatteryPtr(id);
    if (b == nullptr) {
        throw BatteryNotFoundException(id);
    }
    return analyzer.analyze(b);
}

SimulationRecord BatteryManager::runSimulation(const std::string& id,
                                               const std::string& mode,
                                               double startSoc,
                                               int cycles,
                                               std::vector<SimulationStep>& outSteps,
                                               bool applyToBattery) {
    Battery* target = findBatteryPtr(id);
    if (target == nullptr) {
        throw BatteryNotFoundException(id);
    }
    if (mode != "Charge" && mode != "Discharge") {
        throw InvalidInputException("Simulation mode must be 'Charge' or 'Discharge'.");
    }
    if (startSoc < 0.0 || startSoc > 100.0) {
        throw InvalidInputException("Starting SOC must be between 0% and 100%.");
    }
    if (cycles < 1 || cycles > 50) {
        throw InvalidInputException("Simulation cycles must be between 1 and 50.");
    }

    // Syllabus Concept: Fixed-size C-style array for cycle step buffer
    const int MAX_SIM_STEPS = 50;
    SimulationStep stepArray[MAX_SIM_STEPS];

    double simSoc = startSoc;
    double simTemp = target->getTemperature();
    double simCap = target->getCapacity();
    double nomCap = target->getNominalCapacity();
    double nomV = target->getNominalVoltage();
    double simSoh = target->getSOH();
    double simVolt = target->getVoltage();

    int c = 0;
    while (c < cycles && c < MAX_SIM_STEPS) {
        if (mode == "Charge") {
            simSoc = clampValue(simSoc + 6.5, 0.0, 100.0);
            simTemp = clampValue(simTemp + 0.65, -20.0, 65.0);
        } else {
            simSoc = clampValue(simSoc - 5.5, 0.0, 100.0);
            simTemp = clampValue(simTemp + 0.85, -20.0, 65.0);
        }

        // Slight simulated thermal/cycle capacity fade
        simCap = clampValue(simCap - 0.015, 0.0, nomCap);
        simSoh = clampValue((simCap / nomCap) * 100.0, 0.0, 100.0);

        // Voltage tracks SOC within [0.88 * nomV, 1.03 * nomV]
        simVolt = nomV * (0.88 + 0.15 * (simSoc / 100.0));

        std::string stepStatus = monitor.evaluateReading(simVolt, nomV, simTemp, simSoc, simSoh, thresholds);

        stepArray[c].cycle = c + 1;
        stepArray[c].soc = simSoc;
        stepArray[c].voltage = simVolt;
        stepArray[c].temperature = simTemp;
        stepArray[c].soh = simSoh;
        stepArray[c].status = stepStatus;
        ++c;
    }

    outSteps.clear();
    for (int i = 0; i < cycles; ++i) {
        outSteps.push_back(stepArray[i]);
    }

    if (applyToBattery) {
        target->setSOC(simSoc);
        target->setVoltage(simVolt);
        target->setTemperature(simTemp);
        target->setCapacity(simCap);
        target->setCycleCount(target->getCycleCount() + cycles);
        target->refreshMetrics(thresholds);
        monitor.recordSnapshot(target, thresholds);
        alertManager.evaluateBattery(target, thresholds);
    }

    SimulationRecord rec;
    std::ostringstream oss;
    oss << "SIM-" << nextSimNum++;
    rec.simId = oss.str();
    rec.batteryId = id;
    rec.mode = mode;
    rec.cycles = cycles;
    rec.startSoc = startSoc;
    rec.endSoc = simSoc;
    rec.endVoltage = simVolt;
    rec.endTemp = simTemp;
    rec.endSoh = simSoh;
    rec.status = monitor.evaluateReading(simVolt, nomV, simTemp, simSoc, simSoh, thresholds);
    rec.timestamp = getCurrentTimestamp();

    simulationHistory.push_back(rec);
    return rec;
}

void BatteryManager::addLoadedSimulation(const SimulationRecord& rec) {
    simulationHistory.push_back(rec);
    if (rec.simId.size() > 4 && rec.simId.substr(0, 4) == "SIM-") {
        try {
            int num = std::stoi(rec.simId.substr(4));
            if (num >= nextSimNum) {
                nextSimNum = num + 1;
            }
        } catch (...) {
            // Ignore
        }
    }
}

void BatteryManager::setThresholds(const HealthThresholds& newThresholds) {
    if (newThresholds.minWarningSOH >= newThresholds.minHealthySOH) {
        throw InvalidInputException("Warning SOH threshold must be less than Healthy SOH threshold.");
    }
    if (newThresholds.minWarningSOC >= newThresholds.minHealthySOC) {
        throw InvalidInputException("Warning SOC threshold must be less than Healthy SOC threshold.");
    }
    if (newThresholds.maxHealthyTemp >= newThresholds.maxWarningTemp) {
        throw InvalidInputException("Healthy max temperature must be less than Warning max temperature.");
    }

    this->thresholds = newThresholds;
    this->analyzer.setThresholds(newThresholds);

    for (int i = 0; i < count; ++i) {
        if (batteryTable[i] != nullptr) {
            batteryTable[i]->refreshMetrics(thresholds);
            alertManager.evaluateBattery(batteryTable[i], thresholds);
        }
    }
}
