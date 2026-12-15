#ifndef BATTERY_H
#define BATTERY_H

#include <string>
#include <iostream>
#include "Common.h"
#include "Exceptions.h"

class ReportGenerator; // Forward declaration for friend class

/**
 * Syllabus Concept: Abstract Class & Pure Virtual Functions
 * Defines the polymorphic contract for all EV battery models.
 */
class BatteryBase {
public:
    virtual double calculateSOC() const = 0;
    virtual double calculateSOH() const = 0;
    virtual std::string classifyStatus(const HealthThresholds& thresholds) const = 0;
    virtual std::string getArchitectureName() const = 0;
    virtual BatteryBase* clone() const = 0;

    // Virtual destructor ensures proper cleanup through base-class pointers
    virtual ~BatteryBase() {}
};

/**
 * Syllabus Concept: Multiple Inheritance Interface
 * Provides standardized logging representation.
 */
class Loggable {
public:
    virtual std::string toLogString() const = 0;
    virtual ~Loggable() {}
};

/**
 * Syllabus Concept: Encapsulation, Constructors, Destructors, Static Members,
 * Operator Overloading, Friend Class, Single + Multiple Inheritance.
 */
class Battery : public BatteryBase, public Loggable {
protected:
    std::string id;
    std::string name;
    std::string chemistry;     // NCA, NMC, LFP
    double nominalVoltage;     // V
    double voltage;            // V
    double temperature;        // C
    double nominalCapacity;    // kWh
    double capacity;           // kWh
    int cycleCount;
    double soc;                // %
    double soh;                // %
    std::string status;        // Healthy, Warning, Critical
    std::string lastUpdated;

private:
    // Static data member tracking live Battery objects
    static int totalInstances;

    void validateParameters(const std::string& bId,
                            const std::string& bName,
                            double nomV, double volt,
                            double temp, double nomCap,
                            double cap, int cycles, double sSoc) const;

public:
    // Default constructor
    Battery();

    // Parameterized constructor using initializer list
    Battery(const std::string& id,
            const std::string& name,
            const std::string& chemistry,
            double nominalVoltage,
            double voltage,
            double temperature,
            double nominalCapacity,
            double capacity,
            int cycleCount,
            double soc,
            const std::string& lastUpdated = "");

    // Copy constructor
    Battery(const Battery& other);

    // Assignment operator
    Battery& operator=(const Battery& other);

    // Virtual destructor
    virtual ~Battery();

    // Static member function
    static int getTotalInstances();

    // Polymorphic overrides from BatteryBase
    virtual double calculateSOC() const override;
    virtual double calculateSOH() const override;
    virtual std::string classifyStatus(const HealthThresholds& thresholds) const override;
    virtual std::string getArchitectureName() const override;
    virtual BatteryBase* clone() const override;

    // Override from Loggable
    virtual std::string toLogString() const override;

    // Recalculates SOH and updates status using current thresholds
    void refreshMetrics(const HealthThresholds& thresholds);

    // Getters
    const std::string& getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getChemistry() const { return chemistry; }
    double getNominalVoltage() const { return nominalVoltage; }
    double getVoltage() const { return voltage; }
    double getTemperature() const { return temperature; }
    double getNominalCapacity() const { return nominalCapacity; }
    double getCapacity() const { return capacity; }
    int getCycleCount() const { return cycleCount; }
    double getSOC() const { return soc; }
    double getSOH() const { return soh; }
    const std::string& getStatus() const { return status; }
    const std::string& getLastUpdated() const { return lastUpdated; }

    // Setters with validation using 'this' pointer
    void setName(const std::string& name);
    void setChemistry(const std::string& chemistry);
    void setVoltage(double voltage);
    void setTemperature(double temperature);
    void setCapacity(double capacity);
    void setCycleCount(int cycleCount);
    void setSOC(double soc);
    void setSOH(double soh);
    void setStatus(const std::string& status);
    void setLastUpdated(const std::string& timestamp);

    // Operator overloading
    bool operator==(const Battery& other) const;
    bool operator<(const Battery& other) const; // Compares by SOH

    // Friend function & Friend class
    friend std::ostream& operator<<(std::ostream& os, const Battery& b);
    friend class ReportGenerator;
};

/**
 * Syllabus Concept: Multilevel Inheritance (BatteryBase -> Battery -> HighVoltageBattery)
 * Specialized class for 800V EV architectures with tighter thermal & voltage tolerances.
 */
class HighVoltageBattery : public Battery {
public:
    HighVoltageBattery(const std::string& id,
                       const std::string& name,
                       const std::string& chemistry,
                       double nominalVoltage,
                       double voltage,
                       double temperature,
                       double nominalCapacity,
                       double capacity,
                       int cycleCount,
                       double soc,
                       const std::string& lastUpdated = "");

    HighVoltageBattery(const HighVoltageBattery& other);
    virtual ~HighVoltageBattery() {}

    virtual std::string classifyStatus(const HealthThresholds& thresholds) const override;
    virtual std::string getArchitectureName() const override;
    virtual BatteryBase* clone() const override;
};

#endif // BATTERY_H
