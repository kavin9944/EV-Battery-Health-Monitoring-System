# EV Battery Health Monitoring System (C++17)

A complete, modular **EV Battery Health Monitoring System** built with a **pure C++17 backend** (Standard Library + Winsock2 HTTP server), **CSV file persistence**, and a **responsive dark-mode EV engineering web dashboard** (HTML5, CSS3, JavaScript).

---

## 1. Project Overview & Problem Statement

Electric vehicle battery packs require continuous tracking of voltage, temperature, capacity, State of Charge (SOC), and State of Health (SOH) to detect degradation, thermal stress, and abnormal voltage early.

This project provides a centralized, locally executable platform where **all calculations, validations, CRUD operations, monitoring classifications, simulations, alert generation, and report generation are implemented strictly in C++17** using core college-syllabus concepts (Pointers, Dynamic Memory, OOP, STL, Templates, File Handling, and Exception Handling).

---

## 2. Objectives

- Demonstrate C++17 syllabus concepts in a real, working software architecture.
- Perform rule-based SOC/SOH evaluation and health classification (`Healthy`, `Warning`, `Critical`) in C++.
- Support full CRUD battery management with search, filtering, sorting, and undo-delete.
- Provide an interactive Charge/Discharge cycle simulator (clearly labelled as **simulated data**).
- Persist all records in validated CSV files (`ifstream`, `ofstream`, `fstream`).
- Present telemetry through a clean, responsive EV engineering dashboard.

---

## 3. Technologies Used

- **Backend:** C++17 (`g++ -std=c++17 -Wall -Wextra -pedantic`) + Windows Sockets (`ws2_32`) for local HTTP serving
- **Storage:** CSV & text files (`data/batteries.csv`, `data/monitoring_history.csv`, `data/alerts.csv`, `data/simulation_history.csv`)
- **Frontend:** HTML5, CSS3, Vanilla JavaScript (Canvas charts, responsive grid layout)
- **Zero external frameworks:** No Python, Flask, Node.js, Java, SQL, or third-party C++ libraries.

---

## 4. Software Architecture & File Structure

```text
C++ project/
├── backend/
│   ├── Common.h              # Structs, function/class templates, template specialization
│   ├── Exceptions.h          # Custom exception hierarchy (std::runtime_error)
│   ├── Battery.h / .cpp      # BatteryBase, Loggable, Battery, HighVoltageBattery
│   ├── BatteryAnalyzer.h/.cpp# Rule-based health analysis & pointer arithmetic
│   ├── BatteryMonitor.h/.cpp # Telemetry classification & std::list history
│   ├── AlertManager.h/.cpp   # Alert queue (std::queue) & active alert tracking
│   ├── BatteryManager.h/.cpp # Dynamic Battery** table, CRUD, sort, simulation
│   ├── FileManager.h/.cpp    # CSV read/write/validation (ifstream/ofstream/fstream)
│   ├── ReportGenerator.h/.cpp# Friend class generating fleet & pack reports
│   ├── HttpServer.h/.cpp     # Local Winsock2 HTTP server & JSON API
│   ├── main.cpp              # Entry point
│   └── COMPILE_INSTRUCTIONS.txt
├── data/
│   ├── batteries.csv
│   ├── monitoring_history.csv
│   ├── alerts.csv
│   └── simulation_history.csv
├── frontend/
│   ├── index.html
│   ├── css/style.css
│   └── js/ (api.js, app.js, dashboard.js, batteries.js, monitoring.js, simulation.js, alerts.js)
├── tests/
│   └── test_runner.cpp       # 12 unit tests covering all modules & exceptions
├── README.md
└── SYLLABUS_MAPPING.md
```

---

## 5. Modules Implemented

1. **Overview (Dashboard):** Fleet KPIs (Total, Healthy, Warning, Critical, Avg SOH, Avg SOC, Avg Voltage, Avg Temp), SOH/SOC and Temp/Voltage charts, Recent Alerts, Latest Readings.
2. **Batteries (Management):** Add, View, Search, Filter by status, Sort by SOH/Voltage/SOC, Edit, Delete, Undo Delete.
3. **Monitoring:** Capture fleet or single-pack snapshots, view `Healthy`/`Warning`/`Critical` counts and history.
4. **Health Analysis:** Rule-based SOC, SOH, composite score, voltage deviation, cycle stress factor, condition grade, and actionable recommendations (with educational disclaimer).
5. **Simulation:** Interactive Charge/Discharge cycle simulator (1–50 cycles) with pack gauge, chart, cycle table, and saved history (labelled as simulated data).
6. **Alerts:** Low SOC, Low SOH, High Temperature, and Abnormal Voltage alerts with severity filter, acknowledge, and clear actions.
7. **Data Management:** Inspect CSV file existence, header validity, and row counts; trigger Save All / Reload.
8. **Reports:** Generate and download Fleet Summary or Individual Battery Diagnostic `.txt` reports.
9. **Settings:** Configure `HealthThresholds` and re-evaluate the entire fleet in C++.

---

## 6. How to Compile & Run

### Compile Backend Server (Windows MinGW g++)
```powershell
g++ -std=c++17 -Wall -Wextra -pedantic backend/main.cpp backend/Battery.cpp backend/BatteryAnalyzer.cpp backend/BatteryMonitor.cpp backend/AlertManager.cpp backend/BatteryManager.cpp backend/FileManager.cpp backend/ReportGenerator.cpp backend/HttpServer.cpp -lws2_32 -o ev_monitor.exe
```

### Run Backend Server
```powershell
.\ev_monitor.exe
```
Open your browser to: **http://127.0.0.1:8080**

### Compile & Run Unit Tests
```powershell
g++ -std=c++17 -Wall -Wextra -pedantic tests/test_runner.cpp backend/Battery.cpp backend/BatteryAnalyzer.cpp backend/BatteryMonitor.cpp backend/AlertManager.cpp backend/BatteryManager.cpp backend/FileManager.cpp backend/ReportGenerator.cpp -o run_tests.exe
.\run_tests.exe
```

---

## 7. Testing Results

All 12 unit tests in `tests/test_runner.cpp` passed (`Total Passed: 12 | Failed: 0`) under `-std=c++17 -Wall -Wextra -pedantic`:
- Add Battery & Polymorphism (`Battery` vs `HighVoltageBattery`)
- Search & Sort Batteries (`std::sort`, `std::min_element`, `std::max_element`)
- Update Battery & Metric Recalculation
- Delete & Undo Battery (`std::stack`)
- SOC/SOH Calculation & Composite Score (Pointer Arithmetic)
- Battery Classification Rules (`Healthy` / `Warning` / `Critical`)
- Alert Generation & Queue Processing (`std::queue`)
- CSV Reading & Writing (`FileManager`)
- Charge/Discharge Simulation (`BatteryManager::runSimulation`)
- Invalid Input Exception (`InvalidInputException`)
- Missing File Exception (`FileOperationException`)
- Corrupted CSV Record Exception (`CorruptedRecordException`)
