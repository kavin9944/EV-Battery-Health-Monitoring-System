#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <ctime>

/**
 * Syllabus Concept: Structures (struct)
 * Configurable thresholds for rule-based battery health monitoring & alert generation.
 */
struct HealthThresholds {
    double minHealthySOH;
    double minWarningSOH;
    double minHealthySOC;
    double minWarningSOC;
    double maxHealthyTemp;
    double maxWarningTemp;
    double voltageTolerancePct;

    HealthThresholds()
        : minHealthySOH(80.0),
          minWarningSOH(70.0),
          minHealthySOC(30.0),
          minWarningSOC(20.0),
          maxHealthyTemp(40.0),
          maxWarningTemp(45.0),
          voltageTolerancePct(10.0) {}
};

/**
 * Aggregated fleet KPIs computed strictly by the C++ backend.
 */
struct BatterySummary {
    int totalBatteries;
    int healthyCount;
    int warningCount;
    int criticalCount;
    double avgSOH;
    double avgSOC;
    double avgVoltage;
    double avgTemperature;
};

struct MonitoringRecord {
    std::string recordId;
    std::string batteryId;
    double voltage;
    double temperature;
    double capacity;
    double soc;
    double soh;
    std::string status;
    std::string timestamp;
};

struct AlertRecord {
    std::string alertId;
    std::string batteryId;
    std::string message;
    std::string severity; // "Warning" or "Critical"
    bool acknowledged;
    std::string timestamp;
};

struct SimulationStep {
    int cycle;
    double soc;
    double voltage;
    double temperature;
    double soh;
    std::string status;
};

struct SimulationRecord {
    std::string simId;
    std::string batteryId;
    std::string mode; // "Charge" or "Discharge"
    int cycles;
    double startSoc;
    double endSoc;
    double endVoltage;
    double endTemp;
    double endSoh;
    std::string status;
    std::string timestamp;
};

/**
 * Syllabus Concept: Function Templates
 * Clamps any comparable numeric value between [minVal, maxVal].
 */
template <typename T>
T clampValue(T val, T minVal, T maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

/**
 * Syllabus Concept: Function Templates + Function Pointers
 * Computes the average of a numeric attribute extracted from a vector of items.
 */
template <typename T>
double computeAverage(const std::vector<T>& items, double (*extractor)(const T&)) {
    if (items.empty() || extractor == nullptr) {
        return 0.0;
    }
    double sum = 0.0;
    for (typename std::vector<T>::const_iterator it = items.begin(); it != items.end(); ++it) {
        sum += extractor(*it);
    }
    return sum / static_cast<double>(items.size());
}

/**
 * Syllabus Concept: Function Template & Explicit Template Specialization
 */
template <typename T>
std::string formatMetric(T value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

template <>
inline std::string formatMetric<double>(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

/**
 * Syllabus Concept: Class Template
 * Generic bounded history buffer using std::vector with iterator support.
 */
template <typename T>
class HistoryBuffer {
private:
    std::vector<T> records;
    size_t maxCapacity;

public:
    explicit HistoryBuffer(size_t capacity = 200) : maxCapacity(capacity) {}

    void add(const T& item) {
        if (records.size() >= maxCapacity && maxCapacity > 0) {
            records.erase(records.begin());
        }
        records.push_back(item);
    }

    void clear() {
        records.clear();
    }

    size_t size() const {
        return records.size();
    }

    bool empty() const {
        return records.empty();
    }

    const std::vector<T>& getAll() const {
        return records;
    }

    typename std::vector<T>::const_iterator begin() const { return records.begin(); }
    typename std::vector<T>::const_iterator end() const { return records.end(); }
};

/**
 * Utility: Returns current local timestamp formatted as YYYY-MM-DD HH:MM:SS.
 */
inline std::string getCurrentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* localTm = std::localtime(&now);
    if (localTm == nullptr) {
        return "2026-01-01 00:00:00";
    }
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localTm);
    return std::string(buf);
}

/**
 * Utility: Escapes a string for safe JSON output.
 */
inline std::string escapeJson(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i];
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:   out += c; break;
        }
    }
    return out;
}

#endif // COMMON_H
