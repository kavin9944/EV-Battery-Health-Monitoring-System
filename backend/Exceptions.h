#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

/**
 * Syllabus Concept: Exception Handling - Custom Exception Hierarchy
 * Base exception class inheriting from std::runtime_error.
 */
class BatterySystemException : public std::runtime_error {
public:
    explicit BatterySystemException(const std::string& message)
        : std::runtime_error(message) {}
};

/**
 * Thrown when user or API input fails validation (e.g., negative voltage, out-of-range SOC).
 */
class InvalidInputException : public BatterySystemException {
public:
    explicit InvalidInputException(const std::string& message)
        : BatterySystemException("Invalid Input: " + message) {}
};

/**
 * Thrown when a requested Battery ID does not exist in the system.
 */
class BatteryNotFoundException : public BatterySystemException {
public:
    explicit BatteryNotFoundException(const std::string& batteryId)
        : BatterySystemException("Battery not found: " + batteryId) {}
};

/**
 * Thrown when a CSV or report file cannot be opened, read, or written.
 */
class FileOperationException : public BatterySystemException {
public:
    explicit FileOperationException(const std::string& message)
        : BatterySystemException("File Operation Error: " + message) {}
};

/**
 * Thrown when a CSV row has missing columns or non-numeric values.
 */
class CorruptedRecordException : public BatterySystemException {
public:
    explicit CorruptedRecordException(const std::string& message)
        : BatterySystemException("Corrupted CSV Record: " + message) {}
};

#endif // EXCEPTIONS_H
