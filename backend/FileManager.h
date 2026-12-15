#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include <vector>
#include "BatteryManager.h"
#include "Exceptions.h"

struct CsvFileStatus {
    std::string name;
    std::string path;
    bool exists;
    bool validHeader;
    int recordCount;
    std::string statusMessage;
};

/**
 * Syllabus Concept: File Handling (ifstream, ofstream, fstream) & Exception Handling.
 * Manages reading, writing, and validating CSV files for batteries, monitoring, alerts, and simulation.
 */
class FileManager {
private:
    std::string dataDir;

    static std::vector<std::string> splitCsvLine(const std::string& line);
    static std::string sanitizeCsvField(const std::string& value);
    static double parseDoubleSafe(const std::string& str, const std::string& fieldName, int lineNum);
    static int parseIntSafe(const std::string& str, const std::string& fieldName, int lineNum);

public:
    explicit FileManager(const std::string& dataDirectory = "data");

    void setDataDir(const std::string& dir) { dataDir = dir; }
    const std::string& getDataDir() const { return dataDir; }

    // Load methods
    int loadBatteries(BatteryManager& manager);
    int loadMonitoringHistory(BatteryManager& manager);
    int loadAlerts(BatteryManager& manager);
    int loadSimulationHistory(BatteryManager& manager);
    void loadAll(BatteryManager& manager);

    // Save methods
    void saveBatteries(const BatteryManager& manager) const;
    void saveMonitoringHistory(const BatteryManager& manager) const;
    void saveAlerts(const BatteryManager& manager) const;
    void saveSimulationHistory(const BatteryManager& manager) const;
    void saveAll(const BatteryManager& manager) const;

    // Appends a single log line using std::fstream in append mode
    void appendLogEntry(const std::string& logFileName, const std::string& entry) const;

    // Inspects CSV files for Data Management module
    std::vector<CsvFileStatus> getCsvStatusList() const;
};

#endif // FILE_MANAGER_H
