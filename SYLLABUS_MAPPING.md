# C++17 Syllabus Concept Mapping (Viva Preparation Guide)

Every concept listed below is genuinely implemented in the EV Battery Health Monitoring System codebase.

---

## A. Basic C++ Concepts

| Concept | File(s) | Class / Function | What It Does | Viva Explanation |
|---|---|---|---|---|
| **Variables & Data Types** | `backend/Battery.h`, `backend/Common.h` | `Battery`, `HealthThresholds` | Stores `double` (voltage, temp, SOC, SOH), `int` (cycleCount), `std::string` (id, status), `bool` (acknowledged). | Choosing appropriate primitive and string types ensures accurate telemetry calculations. |
| **Input / Output** | `backend/main.cpp`, `backend/Battery.cpp` | `main()`, `operator<<` | Prints server status, CSV load counts, and formatted `Battery` logs using `std::cout` / `std::ostream`. | Standard streams handle console diagnostics and formatted object output. |
| **if / else-if / else** | `backend/BatteryMonitor.cpp`, `backend/Battery.cpp` | `BatteryMonitor::evaluateReading()`, `Battery::classifyStatus()` | Evaluates SOH, SOC, temperature, and voltage deviation against thresholds to return `Critical`, `Warning`, or `Healthy`. | Conditional branching implements deterministic rule-based health classification. |
| **for & while Loops** | `backend/BatteryManager.cpp`, `backend/FileManager.cpp` | `BatteryManager::runSimulation()`, `FileManager::loadBatteries()` | `while` loop steps through simulation cycles; `while(getline(...))` reads CSV rows; `for` loops iterate over battery tables. | Loops process multi-cycle simulations and variable-length CSV files cleanly. |
| **Arrays** | `backend/BatteryManager.cpp`, `backend/BatteryAnalyzer.cpp` | `runSimulation()`, `computeCompositeScore()` | Uses fixed-size array `SimulationStep stepArray[50]` and `double weights[4]`. | Fixed arrays provide bounded, zero-overhead storage for cycle steps and scoring weights. |
| **Structures (`struct`)** | `backend/Common.h`, `backend/BatteryAnalyzer.h` | `HealthThresholds`, `BatterySummary`, `MonitoringRecord`, `AlertRecord`, `SimulationStep`, `AnalysisResult` | Groups related telemetry fields and configuration thresholds into lightweight value types. | Structs bundle related data fields cleanly when encapsulation/inheritance isn't needed. |

---

## B. Pointers and Dynamic Memory

| Concept | File(s) | Class / Function | What It Does | Viva Explanation |
|---|---|---|---|---|
| **Pointer Declaration, Dereferencing & `nullptr`** | `backend/BatteryManager.cpp`, `backend/AlertManager.cpp` | `findBatteryPtr()`, `getLatestActiveAlertPtr()` | Returns `Battery*` or `const AlertRecord*`, returning `nullptr` when not found; dereferenced safely after null-checks. | Returning `nullptr` avoids exceptions for optional lookups while preventing invalid memory access. |
| **Pointer Arithmetic & Pointer-to-Array** | `backend/BatteryAnalyzer.cpp` | `BatteryAnalyzer::computeCompositeScore(const double (*metrics)[4])` | Uses pointer-to-array `const double (*metrics)[4]` and iterates with `*(valPtr + i) * *(wPtr + i)`. | Pointer arithmetic traverses contiguous array elements directly via memory offsets. |
| **Array of Pointers & Pointer-to-Pointer** | `backend/BatteryManager.h`, `backend/BatteryManager.cpp` | `Battery** batteryTable;` in `BatteryManager` | Dynamically allocates an array of `Battery*` pointers (`new Battery*[tableCapacity]`) and resizes it on demand. | Storing `Battery*` pointers enables polymorphism (`Battery` and `HighVoltageBattery`) in one table. |
| **Dynamic Memory (`new` / `delete`), Leak & Dangling Prevention** | `backend/BatteryManager.cpp` | `addBattery()`, `deleteBattery()`, `clearAllBatteries()`, `~BatteryManager()` | Allocates `new Battery(...)`, deletes in destructor/delete, and immediately sets pointers to `nullptr`. | Setting deleted pointers to `nullptr` prevents dangling pointers; RAII destructor prevents leaks. |
| **Reference Variables** | `backend/HttpServer.h`, `backend/BatteryManager.cpp` | `HttpServer`, `Battery::operator=`, `runSimulation(..., std::vector<SimulationStep>& outSteps)` | Passes large objects (`BatteryManager&`, `std::vector&`) by reference to avoid expensive copies and allow output mutation. | References act as safe, non-null aliases for existing objects. |
| **Function Pointers** | `backend/BatteryManager.h`, `backend/Common.h` | `typedef bool (*BatterySortFn)(const Battery*, const Battery*);`, `computeAverage(..., double (*extractor)(const T&))` | Passes comparison functions (`compareBySohAsc`, `compareByVoltageDesc`) and metric extractors (`extractSOH`) dynamically. | Function pointers parameterize sorting and aggregation algorithms without duplicating code. |

---

## C. Object-Oriented Programming

| Concept | File(s) | Class / Function | What It Does | Viva Explanation |
|---|---|---|---|---|
| **Encapsulation & Access Specifiers** | `backend/Battery.h` | `Battery` (`private`, `protected`, `public`) | Protects internal fields (`voltage`, `soc`, `soh`) behind validated setters and const getters. | Encapsulation ensures invalid values (like SOC > 100%) can never corrupt battery state. |
| **Abstract Class & Pure Virtual Functions** | `backend/Battery.h` | `BatteryBase`, `Loggable` | Defines `calculateSOC() = 0`, `calculateSOH() = 0`, `classifyStatus() = 0`, `toLogString() = 0` and virtual destructors. | Abstract classes enforce a common interface for all battery types. |
| **Single, Multiple & Multilevel Inheritance** | `backend/Battery.h` | `Battery : public BatteryBase, public Loggable` and `HighVoltageBattery : public Battery` | `Battery` inherits from two interfaces (multiple); `HighVoltageBattery` extends `Battery` (multilevel) with tighter 800V thermal limits. | Models real-world 400V vs 800V EV pack specialization without duplicating shared fields. |
| **Polymorphism & Base-Class Pointers** | `backend/BatteryManager.cpp` | `addBattery()`, `analyzeBattery()` | Stores `HighVoltageBattery*` inside `Battery*` table; `classifyStatus()` and `getArchitectureName()` dispatch dynamically. | Virtual dispatch lets the same code handle 400V and 800V packs automatically. |
| **Constructors, Initializer Lists, Copy Constructor & Destructor** | `backend/Battery.cpp` | `Battery::Battery()`, `Battery(id, ...)`, `Battery(const Battery&)`, `~Battery()` | Initializes members via initializer lists, validates parameters, and updates `totalInstances`. | Copy constructor ensures safe object duplication (e.g., for `undoStack` and exception rollback). |
| **Static Data Members & Functions** | `backend/Battery.h`, `backend/AlertManager.h` | `Battery::totalInstances`, `Battery::getTotalInstances()`, `AlertManager::nextAlertNumber` | Tracks live `Battery` object count across the whole program and generates unique alert IDs. | Static members belong to the class rather than any single instance. |
| **Function & Operator Overloading** | `backend/BatteryManager.h`, `backend/Battery.h` | `searchBatteries(query)` vs `searchBatteries(status, minSOH)`; `operator==`, `operator<`, `operator<<` | Provides two search signatures and lets `Battery` objects be compared by ID (`==`), sorted by SOH (`<`), and printed (`<<`). | Overloading makes the API intuitive and idiomatic in C++. |
| **Friend Class & Friend Function** | `backend/Battery.h`, `backend/ReportGenerator.cpp` | `friend class ReportGenerator;`, `friend std::ostream& operator<<` | Allows `ReportGenerator` to format protected battery fields directly into fleet/pack reports. | Grants controlled internal access to a trusted reporting class. |

---

## D. STL and Templates

| Concept | File(s) | Class / Function | What It Does | Viva Explanation |
|---|---|---|---|---|
| **Function Templates & Specialization** | `backend/Common.h` | `clampValue<T>()`, `computeAverage<T>()`, `formatMetric<double>()` | Clamps values, computes fleet averages generically, and formats `double` to 2 decimal places. | Templates eliminate duplicate code across numeric types. |
| **Class Template** | `backend/Common.h` | `HistoryBuffer<T>` | Bounded generic buffer storing `MonitoringRecord` snapshots with `begin()`/`end()` iterators. | Reusable container wrapper parameterized by record type. |
| **STL Containers (`vector`, `list`, `set`, `map`, `stack`, `queue`)** | `BatteryManager.h`, `BatteryMonitor.h`, `AlertManager.h` | `vector` (results/alerts), `list` (monitoring history), `set` (unique IDs/alert keys), `map` (ID->index lookup), `stack` (undo delete), `queue` (alert FIFO) | Each container matches its access pattern: O(log n) lookup (`map`), LIFO undo (`stack`), FIFO alerts (`queue`). | Choosing the right STL container optimizes both clarity and performance. |
| **Iterators & Range-Based `for`** | `backend/BatteryMonitor.cpp`, `backend/Common.h` | `getHistory()`, `computeAverage()` | Uses `begin()`/`end()` iterators and range-based `for (const Battery* b : list)`. | Iterators decouple algorithms from underlying container storage. |
| **STL Algorithms (`sort`, `find`, `count`, `reverse`, `min_element`, `max_element`)** | `backend/BatteryManager.cpp`, `backend/BatteryMonitor.cpp`, `backend/AlertManager.cpp` | `getSortedBatteries()`, `getLowestHealthBatteryPtr()`, `getHighestHealthBatteryPtr()`, `countByStatus()`, `getHistory()` | Sorts packs, finds min/max SOH packs, counts status occurrences, and reverses history to newest-first. | Standard algorithms are tested, concise, and expressive. |

---

## E. Exception Handling

| Concept | File(s) | Class / Function | What It Does | Viva Explanation |
|---|---|---|---|---|
| **Custom Exception Hierarchy** | `backend/Exceptions.h` | `BatterySystemException` -> `InvalidInputException`, `BatteryNotFoundException`, `FileOperationException`, `CorruptedRecordException` | Inherits from `std::runtime_error` to distinguish validation, lookup, file I/O, and CSV parse errors. | Allows callers (like `HttpServer`) to map errors to HTTP 400/404/500 cleanly. |
| **`try` / `catch` / `throw` & Rethrowing** | `backend/BatteryManager.cpp`, `backend/FileManager.cpp`, `backend/HttpServer.cpp` | `updateBattery()`, `parseDoubleSafe()`, `handleApiRequest()` | Validates inputs, rolls back `Battery` state on failure and rethrows (`throw;`), and catches domain exceptions at the API boundary. | Guarantees basic exception safety (no partial/corrupted updates) and clean error reporting. |
