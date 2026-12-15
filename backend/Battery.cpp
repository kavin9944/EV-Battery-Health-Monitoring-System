#include "Battery.h"
#include <cmath>
#include <sstream>
#include <iomanip>

int Battery::totalInstances = 0;

int Battery::getTotalInstances() {
    return totalInstances;
}

void Battery::validateParameters(const std::string& bId,
                                 const std::string& bName,
                                 double nomV, double volt,
                                 double temp, double nomCap,
                                 double cap, int cycles, double sSoc) const {
    if (bId.empty()) {
        throw InvalidInputException("Battery ID cannot be empty.");
    }
    if (bName.empty()) {
        throw InvalidInputException("Battery name cannot be empty.");
    }
    if (nomV <= 0.0 || nomV > 1500.0) {
        throw InvalidInputException("Nominal voltage must be between 1 and 1500 V.");
    }
    if (volt < 0.0 || volt > 1600.0) {
        throw InvalidInputException("Measured voltage must be between 0 and 1600 V.");
    }
    if (temp < -40.0 || temp > 120.0) {
        throw InvalidInputException("Temperature must be between -40 C and 120 C.");
    }
    if (nomCap <= 0.0 || nomCap > 500.0) {
        throw InvalidInputException("Nominal capacity must be between 1 and 500 kWh.");
    }
    if (cap < 0.0 || cap > nomCap * 1.05) {
        throw InvalidInputException("Measured capacity cannot be negative or exceed nominal capacity.");
    }
    if (cycles < 0) {
        throw InvalidInputException("Cycle count cannot be negative.");
    }
    if (sSoc < 0.0 || sSoc > 100.0) {
        throw InvalidInputException("State of Charge (SOC) must be between 0% and 100%.");
    }
}

Battery::Battery()
    : id("EV-BAT-000"),
      name("Default EV Pack"),
      chemistry("NMC"),
      nominalVoltage(400.0),
      voltage(400.0),
      temperature(25.0),
      nominalCapacity(75.0),
      capacity(75.0),
      cycleCount(0),
      soc(100.0),
      soh(100.0),
      status("Healthy"),
      lastUpdated(getCurrentTimestamp()) {
    ++totalInstances;
}

Battery::Battery(const std::string& id,
                 const std::string& name,
                 const std::string& chemistry,
                 double nominalVoltage,
                 double voltage,
                 double temperature,
                 double nominalCapacity,
                 double capacity,
                 int cycleCount,
                 double soc,
                 const std::string& lastUpdated)
    : id(id),
      name(name),
      chemistry(chemistry.empty() ? "NMC" : chemistry),
      nominalVoltage(nominalVoltage),
      voltage(voltage),
      temperature(temperature),
      nominalCapacity(nominalCapacity),
      capacity(capacity),
      cycleCount(cycleCount),
      soc(soc),
      soh(100.0),
      status("Healthy"),
      lastUpdated(lastUpdated.empty() ? getCurrentTimestamp() : lastUpdated) {
    validateParameters(id, name, nominalVoltage, voltage, temperature, nominalCapacity, capacity, cycleCount, soc);
    this->soh = calculateSOH();
    HealthThresholds defaults;
    this->status = classifyStatus(defaults);
    ++totalInstances;
}

Battery::Battery(const Battery& other)
    : id(other.id),
      name(other.name),
      chemistry(other.chemistry),
      nominalVoltage(other.nominalVoltage),
      voltage(other.voltage),
      temperature(other.temperature),
      nominalCapacity(other.nominalCapacity),
      capacity(other.capacity),
      cycleCount(other.cycleCount),
      soc(other.soc),
      soh(other.soh),
      status(other.status),
      lastUpdated(other.lastUpdated) {
    ++totalInstances;
}

Battery& Battery::operator=(const Battery& other) {
    if (this == &other) {
        return *this;
    }
    this->id = other.id;
    this->name = other.name;
    this->chemistry = other.chemistry;
    this->nominalVoltage = other.nominalVoltage;
    this->voltage = other.voltage;
    this->temperature = other.temperature;
    this->nominalCapacity = other.nominalCapacity;
    this->capacity = other.capacity;
    this->cycleCount = other.cycleCount;
    this->soc = other.soc;
    this->soh = other.soh;
    this->status = other.status;
    this->lastUpdated = other.lastUpdated;
    return *this;
}

Battery::~Battery() {
    --totalInstances;
}

double Battery::calculateSOC() const {
    return clampValue(this->soc, 0.0, 100.0);
}

double Battery::calculateSOH() const {
    if (nominalCapacity <= 0.0) {
        return 0.0;
    }
    // Simplified rule-based SOH: (Current Usable Capacity / Nominal Capacity) * 100
    double rawSoh = (capacity / nominalCapacity) * 100.0;
    return clampValue(rawSoh, 0.0, 100.0);
}

std::string Battery::classifyStatus(const HealthThresholds& t) const {
    double voltDevPct = (nominalVoltage > 0.0)
        ? (std::fabs(voltage - nominalVoltage) / nominalVoltage) * 100.0
        : 0.0;

    // Critical checks first
    if (soh < t.minWarningSOH ||
        soc < t.minWarningSOC ||
        temperature > t.maxWarningTemp ||
        voltDevPct > (t.voltageTolerancePct * 1.5)) {
        return "Critical";
    }
    // Warning checks
    if (soh < t.minHealthySOH ||
        soc < t.minHealthySOC ||
        temperature > t.maxHealthyTemp ||
        voltDevPct > t.voltageTolerancePct) {
        return "Warning";
    }
    return "Healthy";
}

std::string Battery::getArchitectureName() const {
    return "Standard 400V EV Pack";
}

BatteryBase* Battery::clone() const {
    return new Battery(*this);
}

std::string Battery::toLogString() const {
    std::ostringstream oss;
    oss << "[" << id << "] " << name
        << " | V=" << std::fixed << std::setprecision(1) << voltage << "V"
        << " | T=" << temperature << "C"
        << " | SOC=" << soc << "%"
        << " | SOH=" << soh << "%"
        << " | Status=" << status;
    return oss.str();
}

void Battery::refreshMetrics(const HealthThresholds& thresholds) {
    this->soh = calculateSOH();
    this->status = classifyStatus(thresholds);
    this->lastUpdated = getCurrentTimestamp();
}

void Battery::setName(const std::string& name) {
    if (name.empty()) {
        throw InvalidInputException("Battery name cannot be empty.");
    }
    this->name = name;
}

void Battery::setChemistry(const std::string& chemistry) {
    this->chemistry = chemistry.empty() ? "NMC" : chemistry;
}

void Battery::setVoltage(double voltage) {
    if (voltage < 0.0 || voltage > 1600.0) {
        throw InvalidInputException("Voltage out of valid range (0-1600 V).");
    }
    this->voltage = voltage;
}

void Battery::setTemperature(double temperature) {
    if (temperature < -40.0 || temperature > 120.0) {
        throw InvalidInputException("Temperature out of valid range (-40 to 120 C).");
    }
    this->temperature = temperature;
}

void Battery::setCapacity(double capacity) {
    if (capacity < 0.0 || capacity > nominalCapacity * 1.05) {
        throw InvalidInputException("Capacity cannot be negative or exceed nominal capacity.");
    }
    this->capacity = capacity;
}

void Battery::setCycleCount(int cycleCount) {
    if (cycleCount < 0) {
        throw InvalidInputException("Cycle count cannot be negative.");
    }
    this->cycleCount = cycleCount;
}

void Battery::setSOC(double soc) {
    if (soc < 0.0 || soc > 100.0) {
        throw InvalidInputException("SOC must be between 0% and 100%.");
    }
    this->soc = soc;
}

void Battery::setSOH(double soh) {
    this->soh = clampValue(soh, 0.0, 100.0);
}

void Battery::setStatus(const std::string& status) {
    this->status = status;
}

void Battery::setLastUpdated(const std::string& timestamp) {
    this->lastUpdated = timestamp;
}

bool Battery::operator==(const Battery& other) const {
    return this->id == other.id;
}

bool Battery::operator<(const Battery& other) const {
    return this->soh < other.soh;
}

std::ostream& operator<<(std::ostream& os, const Battery& b) {
    os << b.toLogString();
    return os;
}

// --- HighVoltageBattery (Multilevel Inheritance) ---

HighVoltageBattery::HighVoltageBattery(const std::string& id,
                                       const std::string& name,
                                       const std::string& chemistry,
                                       double nominalVoltage,
                                       double voltage,
                                       double temperature,
                                       double nominalCapacity,
                                       double capacity,
                                       int cycleCount,
                                       double soc,
                                       const std::string& lastUpdated)
    : Battery(id, name, chemistry, nominalVoltage, voltage, temperature,
              nominalCapacity, capacity, cycleCount, soc, lastUpdated) {
    HealthThresholds defaults;
    this->status = classifyStatus(defaults);
}

HighVoltageBattery::HighVoltageBattery(const HighVoltageBattery& other)
    : Battery(other) {}

std::string HighVoltageBattery::classifyStatus(const HealthThresholds& t) const {
    // 800V packs have stricter thermal margin (-2 C tighter than standard 400V packs)
    HealthThresholds hvThresholds = t;
    hvThresholds.maxHealthyTemp = t.maxHealthyTemp - 2.0;
    hvThresholds.maxWarningTemp = t.maxWarningTemp - 2.0;
    return Battery::classifyStatus(hvThresholds);
}

std::string HighVoltageBattery::getArchitectureName() const {
    return "High-Voltage 800V EV Pack";
}

BatteryBase* HighVoltageBattery::clone() const {
    return new HighVoltageBattery(*this);
}
