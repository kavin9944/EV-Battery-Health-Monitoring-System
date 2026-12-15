#include "FileManager.h"
#include <fstream>
#include <sstream>
#include <iomanip>

FileManager::FileManager(const std::string& dataDirectory)
    : dataDir(dataDirectory) {}

std::vector<std::string> FileManager::splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        // Trim trailing '\r' for Windows CRLF files
        if (!item.empty() && item.back() == '\r') {
            item.pop_back();
        }
        fields.push_back(item);
    }
    // Handle trailing comma
    if (!line.empty() && line.back() == ',') {
        fields.push_back("");
    }
    return fields;
}

std::string FileManager::sanitizeCsvField(const std::string& value) {
    std::string out = value;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] == ',' || out[i] == '\n' || out[i] == '\r') {
            out[i] = ';';
        }
    }
    return out;
}

double FileManager::parseDoubleSafe(const std::string& str, const std::string& fieldName, int lineNum) {
    try {
        size_t idx = 0;
        double val = std::stod(str, &idx);
        if (idx != str.size()) {
            throw CorruptedRecordException("Non-numeric characters in " + fieldName + " at line " + std::to_string(lineNum));
        }
        return val;
    } catch (const CorruptedRecordException&) {
        throw; // Rethrow our domain exception
    } catch (const std::exception&) {
        throw CorruptedRecordException("Invalid floating-point value for " + fieldName + " at line " + std::to_string(lineNum));
    }
}

int FileManager::parseIntSafe(const std::string& str, const std::string& fieldName, int lineNum) {
    try {
        size_t idx = 0;
        int val = std::stoi(str, &idx);
        if (idx != str.size()) {
            throw CorruptedRecordException("Non-integer characters in " + fieldName + " at line " + std::to_string(lineNum));
        }
        return val;
    } catch (const CorruptedRecordException&) {
        throw;
    } catch (const std::exception&) {
        throw CorruptedRecordException("Invalid integer value for " + fieldName + " at line " + std::to_string(lineNum));
    }
}

int FileManager::loadBatteries(BatteryManager& manager) {
    std::string path = dataDir + "/batteries.csv";
    std::ifstream inFile(path.c_str());
    if (!inFile.is_open()) {
        throw FileOperationException("Unable to open batteries CSV file: " + path);
    }

    std::string line;
    if (!std::getline(inFile, line)) {
        throw CorruptedRecordException("Empty batteries.csv file (missing header).");
    }

    int loaded = 0;
    int lineNum = 1;
    while (std::getline(inFile, line)) {
        ++lineNum;
        if (line.empty() || line == "\r") continue;

        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() < 13) {
            throw CorruptedRecordException("batteries.csv line " + std::to_string(lineNum) + " has fewer than 13 columns.");
        }

        double nomV = parseDoubleSafe(cols[3], "nominalVoltage", lineNum);
        double volt = parseDoubleSafe(cols[4], "voltage", lineNum);
        double temp = parseDoubleSafe(cols[5], "temperature", lineNum);
        double nomCap = parseDoubleSafe(cols[6], "nominalCapacity", lineNum);
        double cap = parseDoubleSafe(cols[7], "capacity", lineNum);
        int cycles = parseIntSafe(cols[8], "cycleCount", lineNum);
        double soc = parseDoubleSafe(cols[9], "soc", lineNum);

        Battery b(cols[0], cols[1], cols[2], nomV, volt, temp, nomCap, cap, cycles, soc, cols[12]);
        manager.addLoadedBattery(b);
        ++loaded;
    }

    inFile.close();
    return loaded;
}

int FileManager::loadMonitoringHistory(BatteryManager& manager) {
    std::string path = dataDir + "/monitoring_history.csv";
    std::ifstream inFile(path.c_str());
    if (!inFile.is_open()) {
        throw FileOperationException("Unable to open monitoring history CSV: " + path);
    }

    std::string line;
    if (!std::getline(inFile, line)) {
        return 0;
    }

    int loaded = 0;
    int lineNum = 1;
    while (std::getline(inFile, line)) {
        ++lineNum;
        if (line.empty() || line == "\r") continue;

        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() < 9) {
            throw CorruptedRecordException("monitoring_history.csv line " + std::to_string(lineNum) + " has fewer than 9 columns.");
        }

        MonitoringRecord rec;
        rec.recordId = cols[0];
        rec.batteryId = cols[1];
        rec.voltage = parseDoubleSafe(cols[2], "voltage", lineNum);
        rec.temperature = parseDoubleSafe(cols[3], "temperature", lineNum);
        rec.capacity = parseDoubleSafe(cols[4], "capacity", lineNum);
        rec.soc = parseDoubleSafe(cols[5], "soc", lineNum);
        rec.soh = parseDoubleSafe(cols[6], "soh", lineNum);
        rec.status = cols[7];
        rec.timestamp = cols[8];

        manager.getMonitor().addLoadedRecord(rec);
        ++loaded;
    }

    inFile.close();
    return loaded;
}

int FileManager::loadAlerts(BatteryManager& manager) {
    std::string path = dataDir + "/alerts.csv";
    std::ifstream inFile(path.c_str());
    if (!inFile.is_open()) {
        throw FileOperationException("Unable to open alerts CSV: " + path);
    }

    std::string line;
    if (!std::getline(inFile, line)) {
        return 0;
    }

    int loaded = 0;
    int lineNum = 1;
    while (std::getline(inFile, line)) {
        ++lineNum;
        if (line.empty() || line == "\r") continue;

        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() < 6) {
            throw CorruptedRecordException("alerts.csv line " + std::to_string(lineNum) + " has fewer than 6 columns.");
        }

        AlertRecord rec;
        rec.alertId = cols[0];
        rec.batteryId = cols[1];
        rec.message = cols[2];
        rec.severity = cols[3];
        rec.acknowledged = (cols[4] == "1" || cols[4] == "true");
        rec.timestamp = cols[5];

        manager.getAlertManager().addLoadedAlert(rec);
        ++loaded;
    }

    inFile.close();
    return loaded;
}

int FileManager::loadSimulationHistory(BatteryManager& manager) {
    std::string path = dataDir + "/simulation_history.csv";
    std::ifstream inFile(path.c_str());
    if (!inFile.is_open()) {
        throw FileOperationException("Unable to open simulation history CSV: " + path);
    }

    std::string line;
    if (!std::getline(inFile, line)) {
        return 0;
    }

    int loaded = 0;
    int lineNum = 1;
    while (std::getline(inFile, line)) {
        ++lineNum;
        if (line.empty() || line == "\r") continue;

        std::vector<std::string> cols = splitCsvLine(line);
        if (cols.size() < 11) {
            throw CorruptedRecordException("simulation_history.csv line " + std::to_string(lineNum) + " has fewer than 11 columns.");
        }

        SimulationRecord rec;
        rec.simId = cols[0];
        rec.batteryId = cols[1];
        rec.mode = cols[2];
        rec.cycles = parseIntSafe(cols[3], "cycles", lineNum);
        rec.startSoc = parseDoubleSafe(cols[4], "startSoc", lineNum);
        rec.endSoc = parseDoubleSafe(cols[5], "endSoc", lineNum);
        rec.endVoltage = parseDoubleSafe(cols[6], "endVoltage", lineNum);
        rec.endTemp = parseDoubleSafe(cols[7], "endTemp", lineNum);
        rec.endSoh = parseDoubleSafe(cols[8], "endSoh", lineNum);
        rec.status = cols[9];
        rec.timestamp = cols[10];

        manager.addLoadedSimulation(rec);
        ++loaded;
    }

    inFile.close();
    return loaded;
}

void FileManager::loadAll(BatteryManager& manager) {
    loadBatteries(manager);
    loadMonitoringHistory(manager);
    loadAlerts(manager);
    loadSimulationHistory(manager);
}

void FileManager::saveBatteries(const BatteryManager& manager) const {
    std::string path = dataDir + "/batteries.csv";
    std::ofstream outFile(path.c_str());
    if (!outFile.is_open()) {
        throw FileOperationException("Unable to write batteries CSV file: " + path);
    }

    outFile << "id,name,chemistry,nominalVoltage,voltage,temperature,nominalCapacity,capacity,cycleCount,soc,soh,status,lastUpdated\n";
    outFile << std::fixed << std::setprecision(1);

    std::vector<const Battery*> list = manager.getAllBatteries();
    for (const Battery* b : list) {
        outFile << sanitizeCsvField(b->getId()) << ","
                << sanitizeCsvField(b->getName()) << ","
                << sanitizeCsvField(b->getChemistry()) << ","
                << b->getNominalVoltage() << ","
                << b->getVoltage() << ","
                << b->getTemperature() << ","
                << b->getNominalCapacity() << ","
                << b->getCapacity() << ","
                << b->getCycleCount() << ","
                << b->getSOC() << ","
                << b->getSOH() << ","
                << sanitizeCsvField(b->getStatus()) << ","
                << sanitizeCsvField(b->getLastUpdated()) << "\n";
    }
    outFile.close();
}

void FileManager::saveMonitoringHistory(const BatteryManager& manager) const {
    std::string path = dataDir + "/monitoring_history.csv";
    std::ofstream outFile(path.c_str());
    if (!outFile.is_open()) {
        throw FileOperationException("Unable to write monitoring history CSV: " + path);
    }

    outFile << "recordId,batteryId,voltage,temperature,capacity,soc,soh,status,timestamp\n";
    outFile << std::fixed << std::setprecision(1);

    std::vector<MonitoringRecord> list = manager.getMonitor().getHistory();
    // Reverse back to chronological order on disk
    for (int i = static_cast<int>(list.size()) - 1; i >= 0; --i) {
        const MonitoringRecord& r = list[static_cast<size_t>(i)];
        outFile << sanitizeCsvField(r.recordId) << ","
                << sanitizeCsvField(r.batteryId) << ","
                << r.voltage << ","
                << r.temperature << ","
                << r.capacity << ","
                << r.soc << ","
                << r.soh << ","
                << sanitizeCsvField(r.status) << ","
                << sanitizeCsvField(r.timestamp) << "\n";
    }
    outFile.close();
}

void FileManager::saveAlerts(const BatteryManager& manager) const {
    std::string path = dataDir + "/alerts.csv";
    std::ofstream outFile(path.c_str());
    if (!outFile.is_open()) {
        throw FileOperationException("Unable to write alerts CSV: " + path);
    }

    outFile << "alertId,batteryId,message,severity,acknowledged,timestamp\n";
    std::vector<AlertRecord> list = manager.getAlertManager().getAllAlerts();
    for (int i = static_cast<int>(list.size()) - 1; i >= 0; --i) {
        const AlertRecord& a = list[static_cast<size_t>(i)];
        outFile << sanitizeCsvField(a.alertId) << ","
                << sanitizeCsvField(a.batteryId) << ","
                << sanitizeCsvField(a.message) << ","
                << sanitizeCsvField(a.severity) << ","
                << (a.acknowledged ? "1" : "0") << ","
                << sanitizeCsvField(a.timestamp) << "\n";
    }
    outFile.close();
}

void FileManager::saveSimulationHistory(const BatteryManager& manager) const {
    std::string path = dataDir + "/simulation_history.csv";
    std::ofstream outFile(path.c_str());
    if (!outFile.is_open()) {
        throw FileOperationException("Unable to write simulation history CSV: " + path);
    }

    outFile << "simId,batteryId,mode,cycles,startSoc,endSoc,endVoltage,endTemp,endSoh,status,timestamp\n";
    outFile << std::fixed << std::setprecision(1);

    const std::vector<SimulationRecord>& list = manager.getSimulationHistory();
    for (const SimulationRecord& s : list) {
        outFile << sanitizeCsvField(s.simId) << ","
                << sanitizeCsvField(s.batteryId) << ","
                << sanitizeCsvField(s.mode) << ","
                << s.cycles << ","
                << s.startSoc << ","
                << s.endSoc << ","
                << s.endVoltage << ","
                << s.endTemp << ","
                << s.endSoh << ","
                << sanitizeCsvField(s.status) << ","
                << sanitizeCsvField(s.timestamp) << "\n";
    }
    outFile.close();
}

void FileManager::saveAll(const BatteryManager& manager) const {
    saveBatteries(manager);
    saveMonitoringHistory(manager);
    saveAlerts(manager);
    saveSimulationHistory(manager);
}

void FileManager::appendLogEntry(const std::string& logFileName, const std::string& entry) const {
    std::string path = dataDir + "/" + logFileName;
    // Syllabus Concept: std::fstream with ios::out | ios::app
    std::fstream logFile;
    logFile.open(path.c_str(), std::ios::out | std::ios::app);
    if (!logFile.is_open()) {
        throw FileOperationException("Unable to append to log file: " + path);
    }
    logFile << "[" << getCurrentTimestamp() << "] " << entry << "\n";
    logFile.close();
}

std::vector<CsvFileStatus> FileManager::getCsvStatusList() const {
    struct FileCheckSpec {
        const char* name;
        const char* expectedHeaderPrefix;
    };
    const FileCheckSpec specs[4] = {
        {"batteries.csv", "id,name,chemistry"},
        {"monitoring_history.csv", "recordId,batteryId,voltage"},
        {"alerts.csv", "alertId,batteryId,message"},
        {"simulation_history.csv", "simId,batteryId,mode"}
    };

    std::vector<CsvFileStatus> statuses;
    for (int i = 0; i < 4; ++i) {
        CsvFileStatus st;
        st.name = specs[i].name;
        st.path = dataDir + "/" + specs[i].name;
        st.exists = false;
        st.validHeader = false;
        st.recordCount = 0;

        std::ifstream f(st.path.c_str());
        if (!f.is_open()) {
            st.statusMessage = "Missing";
        } else {
            st.exists = true;
            std::string header;
            if (std::getline(f, header)) {
                st.validHeader = (header.find(specs[i].expectedHeaderPrefix) == 0);
            }
            std::string row;
            while (std::getline(f, row)) {
                if (!row.empty() && row != "\r") {
                    ++st.recordCount;
                }
            }
            st.statusMessage = st.validHeader ? "Valid" : "Invalid Header";
            f.close();
        }
        statuses.push_back(st);
    }
    return statuses;
}
