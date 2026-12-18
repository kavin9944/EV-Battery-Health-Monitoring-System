#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
using SocketType = SOCKET;
#define INVALID_SOCK INVALID_SOCKET
#define SOCK_ERR SOCKET_ERROR
#define CLOSE_SOCKET closesocket
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
using SocketType = int;
#define INVALID_SOCK (-1)
#define SOCK_ERR (-1)
#define CLOSE_SOCKET close
#endif

#include "HttpServer.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <cstdlib>

HttpServer::HttpServer(int port,
                       const std::string& frontendDir,
                       BatteryManager& manager,
                       FileManager& fileManager)
    : port(port),
      frontendDir(frontendDir),
      manager(manager),
      fileManager(fileManager),
      reportGen(),
      running(false) {}

void HttpServer::stop() {
    running = false;
}

std::string HttpServer::urlDecode(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.size(); ++i) {
        if (str[i] == '%' && i + 2 < str.size()) {
            std::string hex = str.substr(i + 1, 2);
            char ch = static_cast<char>(std::strtol(hex.c_str(), nullptr, 16));
            result += ch;
            i += 2;
        } else if (str[i] == '+') {
            result += ' ';
        } else {
            result += str[i];
        }
    }
    return result;
}

std::map<std::string, std::string> HttpServer::parseQueryString(const std::string& qs) {
    std::map<std::string, std::string> params;
    std::stringstream ss(qs);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string k = urlDecode(pair.substr(0, eq));
            std::string v = urlDecode(pair.substr(eq + 1));
            params[k] = v;
        } else if (!pair.empty()) {
            params[urlDecode(pair)] = "";
        }
    }
    return params;
}

std::map<std::string, std::string> HttpServer::parseFlatJson(const std::string& json) {
    std::map<std::string, std::string> map;
    size_t i = 0;
    size_t n = json.size();

    auto skipWs = [&]() {
        while (i < n && std::isspace(static_cast<unsigned char>(json[i]))) ++i;
    };

    auto readString = [&]() -> std::string {
        std::string s;
        if (i < n && json[i] == '"') ++i;
        while (i < n && json[i] != '"') {
            if (json[i] == '\\' && i + 1 < n) {
                ++i;
                char esc = json[i];
                if (esc == 'n') s += '\n';
                else if (esc == 'r') s += '\r';
                else if (esc == 't') s += '\t';
                else s += esc;
            } else {
                s += json[i];
            }
            ++i;
        }
        if (i < n && json[i] == '"') ++i;
        return s;
    };

    skipWs();
    if (i < n && json[i] == '{') ++i;

    while (i < n) {
        skipWs();
        if (i < n && json[i] == '}') break;
        if (i < n && json[i] == ',') { ++i; continue; }

        if (i >= n || json[i] != '"') { ++i; continue; }
        std::string key = readString();

        skipWs();
        if (i < n && json[i] == ':') ++i;
        skipWs();

        std::string val;
        if (i < n && json[i] == '"') {
            val = readString();
        } else {
            size_t start = i;
            while (i < n && json[i] != ',' && json[i] != '}' && !std::isspace(static_cast<unsigned char>(json[i]))) {
                ++i;
            }
            val = json.substr(start, i - start);
        }
        map[key] = val;
    }
    return map;
}

std::string HttpServer::getMimeType(const std::string& path) {
    size_t dot = path.rfind('.');
    std::string ext = (dot != std::string::npos) ? path.substr(dot) : "";
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".css")  return "text/css; charset=utf-8";
    if (ext == ".js")   return "application/javascript; charset=utf-8";
    if (ext == ".json") return "application/json; charset=utf-8";
    if (ext == ".svg")  return "image/svg+xml";
    if (ext == ".png")  return "image/png";
    if (ext == ".csv")  return "text/csv; charset=utf-8";
    if (ext == ".txt")  return "text/plain; charset=utf-8";
    return "application/octet-stream";
}

std::string HttpServer::buildJsonError(const std::string& message) {
    return "{\"error\":\"" + escapeJson(message) + "\"}";
}

std::string HttpServer::batteryToJson(const Battery* b) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "{"
        << "\"id\":\"" << escapeJson(b->getId()) << "\","
        << "\"name\":\"" << escapeJson(b->getName()) << "\","
        << "\"chemistry\":\"" << escapeJson(b->getChemistry()) << "\","
        << "\"architecture\":\"" << escapeJson(b->getArchitectureName()) << "\","
        << "\"nominalVoltage\":" << b->getNominalVoltage() << ","
        << "\"voltage\":" << b->getVoltage() << ","
        << "\"temperature\":" << b->getTemperature() << ","
        << "\"nominalCapacity\":" << b->getNominalCapacity() << ","
        << "\"capacity\":" << b->getCapacity() << ","
        << "\"cycleCount\":" << b->getCycleCount() << ","
        << "\"soc\":" << b->getSOC() << ","
        << "\"soh\":" << b->getSOH() << ","
        << "\"status\":\"" << escapeJson(b->getStatus()) << "\","
        << "\"lastUpdated\":\"" << escapeJson(b->getLastUpdated()) << "\""
        << "}";
    return oss.str();
}

std::string HttpServer::serveStaticFile(const std::string& path,
                                        int& statusCode,
                                        std::string& contentType) const {
    if (path.find("..") != std::string::npos) {
        statusCode = 403;
        contentType = "text/plain";
        return "Forbidden";
    }

    std::string rel = (path == "/" || path.empty()) ? "/index.html" : path;
    std::string fullPath = frontendDir + rel;

    std::ifstream file(fullPath.c_str(), std::ios::binary);
    if (!file.is_open()) {
        statusCode = 404;
        contentType = "text/plain";
        return "404 Not Found: " + rel;
    }

    std::ostringstream buf;
    buf << file.rdbuf();
    statusCode = 200;
    contentType = getMimeType(fullPath);
    return buf.str();
}

std::string HttpServer::handleApiRequest(const std::string& method,
                                         const std::string& path,
                                         const std::map<std::string, std::string>& query,
                                         const std::string& body,
                                         int& statusCode) {
    statusCode = 200;

    try {
        // 1. Health check
        if (method == "GET" && path == "/api/health") {
            std::ostringstream oss;
            oss << "{"
                << "\"status\":\"Online\","
                << "\"engine\":\"C++17 Standard Library\","
                << "\"liveBatteryInstances\":" << Battery::getTotalInstances() << ","
                << "\"totalBatteries\":" << manager.getCount() << ","
                << "\"activeAlerts\":" << manager.getAlertManager().getActiveAlertCount() << ","
                << "\"serverTime\":\"" << escapeJson(getCurrentTimestamp()) << "\""
                << "}";
            return oss.str();
        }

        // 2. Dashboard
        if (method == "GET" && path == "/api/dashboard") {
            BatterySummary s = manager.getSummary();
            std::vector<const Battery*> batteries = manager.getAllBatteries();
            std::vector<AlertRecord> alerts = manager.getAlertManager().getAllAlerts();
            std::vector<MonitoringRecord> history = manager.getMonitor().getHistory();

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);
            oss << "{"
                << "\"summary\":{"
                << "\"totalBatteries\":" << s.totalBatteries << ","
                << "\"healthyCount\":" << s.healthyCount << ","
                << "\"warningCount\":" << s.warningCount << ","
                << "\"criticalCount\":" << s.criticalCount << ","
                << "\"avgSOH\":" << s.avgSOH << ","
                << "\"avgSOC\":" << s.avgSOC << ","
                << "\"avgVoltage\":" << s.avgVoltage << ","
                << "\"avgTemperature\":" << s.avgTemperature << ","
                << "\"activeAlerts\":" << manager.getAlertManager().getActiveAlertCount()
                << "},"
                << "\"batteries\":[";
            for (size_t i = 0; i < batteries.size(); ++i) {
                if (i > 0) oss << ",";
                oss << batteryToJson(batteries[i]);
            }
            oss << "],\"recentAlerts\":[";
            size_t aLim = alerts.size() > 6 ? 6 : alerts.size();
            for (size_t i = 0; i < aLim; ++i) {
                if (i > 0) oss << ",";
                const AlertRecord& a = alerts[i];
                oss << "{\"alertId\":\"" << escapeJson(a.alertId) << "\","
                    << "\"batteryId\":\"" << escapeJson(a.batteryId) << "\","
                    << "\"message\":\"" << escapeJson(a.message) << "\","
                    << "\"severity\":\"" << escapeJson(a.severity) << "\","
                    << "\"acknowledged\":" << (a.acknowledged ? "true" : "false") << ","
                    << "\"timestamp\":\"" << escapeJson(a.timestamp) << "\"}";
            }
            oss << "],\"recentReadings\":[";
            size_t hLim = history.size() > 8 ? 8 : history.size();
            for (size_t i = 0; i < hLim; ++i) {
                if (i > 0) oss << ",";
                const MonitoringRecord& r = history[i];
                oss << "{\"recordId\":\"" << escapeJson(r.recordId) << "\","
                    << "\"batteryId\":\"" << escapeJson(r.batteryId) << "\","
                    << "\"voltage\":" << r.voltage << ","
                    << "\"temperature\":" << r.temperature << ","
                    << "\"capacity\":" << r.capacity << ","
                    << "\"soc\":" << r.soc << ","
                    << "\"soh\":" << r.soh << ","
                    << "\"status\":\"" << escapeJson(r.status) << "\","
                    << "\"timestamp\":\"" << escapeJson(r.timestamp) << "\"}";
            }
            oss << "]}";
            return oss.str();
        }

        // 3. Batteries list / search / sort
        if (method == "GET" && path == "/api/batteries") {
            std::string q = query.count("q") ? query.at("q") : "";
            std::string statusF = query.count("status") ? query.at("status") : "";
            std::string sortF = query.count("sort") ? query.at("sort") : "";

            std::vector<const Battery*> list;
            if (!sortF.empty()) {
                if (sortF == "soh_asc") list = manager.getSortedBatteries(BatteryManager::compareBySohAsc);
                else if (sortF == "soh_desc") list = manager.getSortedBatteries(BatteryManager::compareBySohDesc);
                else if (sortF == "voltage_desc") list = manager.getSortedBatteries(BatteryManager::compareByVoltageDesc);
                else if (sortF == "soc_asc") list = manager.getSortedBatteries(BatteryManager::compareBySocAsc);
                else list = manager.getAllBatteries();
            } else {
                list = manager.getAllBatteries();
            }

            std::vector<const Battery*> filtered;
            for (const Battery* b : list) {
                bool matchQ = true;
                if (!q.empty()) {
                    // Use overloaded search
                    std::vector<const Battery*> qRes = manager.searchBatteries(q);
                    matchQ = false;
                    for (const Battery* qr : qRes) {
                        if (qr->getId() == b->getId()) { matchQ = true; break; }
                    }
                }
                bool matchStatus = (statusF.empty() || statusF == "All" || b->getStatus() == statusF);
                if (matchQ && matchStatus) {
                    filtered.push_back(b);
                }
            }

            std::ostringstream oss;
            oss << "{\"batteries\":[";
            for (size_t i = 0; i < filtered.size(); ++i) {
                if (i > 0) oss << ",";
                oss << batteryToJson(filtered[i]);
            }
            oss << "]}";
            return oss.str();
        }

        // 4. Add Battery
        if (method == "POST" && path == "/api/batteries") {
            std::map<std::string, std::string> data = parseFlatJson(body);
            std::string id = data["id"];
            std::string name = data["name"];
            std::string chem = data.count("chemistry") ? data["chemistry"] : "NMC";
            double nomV = std::stod(data["nominalVoltage"]);
            double volt = std::stod(data["voltage"]);
            double temp = std::stod(data["temperature"]);
            double nomCap = std::stod(data["nominalCapacity"]);
            double cap = std::stod(data["capacity"]);
            int cycles = data.count("cycleCount") ? std::stoi(data["cycleCount"]) : 0;
            double soc = std::stod(data["soc"]);

            Battery b(id, name, chem, nomV, volt, temp, nomCap, cap, cycles, soc);
            manager.addBattery(b, true);
            fileManager.saveAll(manager);

            statusCode = 201;
            const Battery* created = manager.findBatteryPtr(id);
            return "{\"message\":\"Battery added\",\"battery\":" + batteryToJson(created) + "}";
        }

        // 5. Undo last delete
        if (method == "POST" && path == "/api/batteries/undo") {
            bool ok = manager.undoLastDelete();
            if (!ok) {
                statusCode = 400;
                return buildJsonError("Nothing to undo or battery ID already exists.");
            }
            fileManager.saveAll(manager);
            return "{\"message\":\"Last deleted battery restored\"}";
        }

        // 6. Update / Delete specific battery: /api/batteries/<id>
        if (path.rfind("/api/batteries/", 0) == 0) {
            std::string id = urlDecode(path.substr(15));
            if (method == "PUT") {
                std::map<std::string, std::string> data = parseFlatJson(body);
                const Battery* existing = manager.findBatteryPtr(id);
                if (existing == nullptr) {
                    throw BatteryNotFoundException(id);
                }
                std::string name = data.count("name") ? data["name"] : existing->getName();
                std::string chem = data.count("chemistry") ? data["chemistry"] : existing->getChemistry();
                double volt = data.count("voltage") ? std::stod(data["voltage"]) : existing->getVoltage();
                double temp = data.count("temperature") ? std::stod(data["temperature"]) : existing->getTemperature();
                double cap = data.count("capacity") ? std::stod(data["capacity"]) : existing->getCapacity();
                int cycles = data.count("cycleCount") ? std::stoi(data["cycleCount"]) : existing->getCycleCount();
                double soc = data.count("soc") ? std::stod(data["soc"]) : existing->getSOC();

                manager.updateBattery(id, name, chem, volt, temp, cap, cycles, soc);
                fileManager.saveAll(manager);
                const Battery* updated = manager.findBatteryPtr(id);
                return "{\"message\":\"Battery updated\",\"battery\":" + batteryToJson(updated) + "}";
            }
            if (method == "DELETE") {
                bool deleted = manager.deleteBattery(id);
                if (!deleted) {
                    throw BatteryNotFoundException(id);
                }
                fileManager.saveBatteries(manager);
                return "{\"message\":\"Battery deleted\",\"id\":\"" + escapeJson(id) + "\"}";
            }
        }

        // 7. Health Analysis
        if (method == "GET" && path == "/api/analysis") {
            std::string id = query.count("id") ? query.at("id") : "";
            std::vector<const Battery*> targets;
            if (!id.empty()) {
                const Battery* b = manager.findBatteryPtr(id);
                if (b == nullptr) throw BatteryNotFoundException(id);
                targets.push_back(b);
            } else {
                targets = manager.getAllBatteries();
            }

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);
            oss << "{\"analyses\":[";
            for (size_t i = 0; i < targets.size(); ++i) {
                if (i > 0) oss << ",";
                AnalysisResult r = manager.analyzeBattery(targets[i]->getId());
                const Battery* b = targets[i];
                double thermalScore = clampValue(100.0 - (b->getTemperature() > 25.0 ? (b->getTemperature() - 25.0) * 2.0 : 0.0), 0.0, 100.0);
                double voltScore = clampValue(100.0 - (r.voltageDeviationPct * 4.0), 0.0, 100.0);
                double metrics[4] = {r.soh, r.soc, thermalScore, voltScore};
                double composite = manager.getAnalyzer().computeCompositeScore(&metrics);

                oss << "{"
                    << "\"batteryId\":\"" << escapeJson(r.batteryId) << "\","
                    << "\"batteryName\":\"" << escapeJson(r.batteryName) << "\","
                    << "\"architecture\":\"" << escapeJson(r.architecture) << "\","
                    << "\"soc\":" << r.soc << ","
                    << "\"soh\":" << r.soh << ","
                    << "\"voltageDeviationPct\":" << r.voltageDeviationPct << ","
                    << "\"cycleStressFactor\":" << r.cycleStressFactor << ","
                    << "\"compositeScore\":" << composite << ","
                    << "\"classification\":\"" << escapeJson(r.classification) << "\","
                    << "\"condition\":\"" << escapeJson(r.condition) << "\","
                    << "\"disclaimer\":\"" << escapeJson(r.disclaimer) << "\","
                    << "\"recommendations\":[";
                for (size_t j = 0; j < r.recommendations.size(); ++j) {
                    if (j > 0) oss << ",";
                    oss << "\"" << escapeJson(r.recommendations[j]) << "\"";
                }
                oss << "]}";
            }
            oss << "]}";
            return oss.str();
        }

        // 8. Monitoring History & Snapshot
        if (method == "GET" && path == "/api/monitoring") {
            std::string bId = query.count("batteryId") ? query.at("batteryId") : "";
            std::vector<MonitoringRecord> hist = manager.getMonitor().getHistory(bId);
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);
            oss << "{"
                << "\"counts\":{"
                << "\"healthy\":" << manager.getMonitor().countByStatus("Healthy") << ","
                << "\"warning\":" << manager.getMonitor().countByStatus("Warning") << ","
                << "\"critical\":" << manager.getMonitor().countByStatus("Critical")
                << "},"
                << "\"history\":[";
            for (size_t i = 0; i < hist.size(); ++i) {
                if (i > 0) oss << ",";
                const MonitoringRecord& r = hist[i];
                oss << "{\"recordId\":\"" << escapeJson(r.recordId) << "\","
                    << "\"batteryId\":\"" << escapeJson(r.batteryId) << "\","
                    << "\"voltage\":" << r.voltage << ","
                    << "\"temperature\":" << r.temperature << ","
                    << "\"capacity\":" << r.capacity << ","
                    << "\"soc\":" << r.soc << ","
                    << "\"soh\":" << r.soh << ","
                    << "\"status\":\"" << escapeJson(r.status) << "\","
                    << "\"timestamp\":\"" << escapeJson(r.timestamp) << "\"}";
            }
            oss << "]}";
            return oss.str();
        }

        if (method == "POST" && path == "/api/monitoring/snapshot") {
            std::map<std::string, std::string> data = parseFlatJson(body);
            std::string id = data.count("batteryId") ? data["batteryId"] : "";
            int recorded = 0;
            if (id.empty() || id == "ALL") {
                std::vector<const Battery*> all = manager.getAllBatteries();
                for (const Battery* b : all) {
                    manager.getMonitor().recordSnapshot(b, manager.getThresholds());
                    ++recorded;
                }
            } else {
                const Battery* b = manager.findBatteryPtr(id);
                if (b == nullptr) throw BatteryNotFoundException(id);
                manager.getMonitor().recordSnapshot(b, manager.getThresholds());
                recorded = 1;
            }
            fileManager.saveMonitoringHistory(manager);
            return "{\"message\":\"Monitoring snapshot captured\",\"count\":" + std::to_string(recorded) + "}";
        }

        // 9. Simulation
        if (method == "GET" && path == "/api/simulation") {
            const std::vector<SimulationRecord>& hist = manager.getSimulationHistory();
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);
            oss << "{\"history\":[";
            for (int i = static_cast<int>(hist.size()) - 1; i >= 0; --i) {
                if (i < static_cast<int>(hist.size()) - 1) oss << ",";
                const SimulationRecord& s = hist[static_cast<size_t>(i)];
                oss << "{\"simId\":\"" << escapeJson(s.simId) << "\","
                    << "\"batteryId\":\"" << escapeJson(s.batteryId) << "\","
                    << "\"mode\":\"" << escapeJson(s.mode) << "\","
                    << "\"cycles\":" << s.cycles << ","
                    << "\"startSoc\":" << s.startSoc << ","
                    << "\"endSoc\":" << s.endSoc << ","
                    << "\"endVoltage\":" << s.endVoltage << ","
                    << "\"endTemp\":" << s.endTemp << ","
                    << "\"endSoh\":" << s.endSoh << ","
                    << "\"status\":\"" << escapeJson(s.status) << "\","
                    << "\"timestamp\":\"" << escapeJson(s.timestamp) << "\"}";
            }
            oss << "]}";
            return oss.str();
        }

        if (method == "POST" && path == "/api/simulation") {
            std::map<std::string, std::string> data = parseFlatJson(body);
            std::string batteryId = data["batteryId"];
            std::string mode = data["mode"];
            double startSoc = std::stod(data["startSoc"]);
            int cycles = std::stoi(data["cycles"]);
            bool apply = !(data.count("apply") && data["apply"] == "false");

            std::vector<SimulationStep> steps;
            SimulationRecord rec = manager.runSimulation(batteryId, mode, startSoc, cycles, steps, apply);
            fileManager.saveAll(manager);

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);
            oss << "{"
                << "\"simulated\":true,"
                << "\"label\":\"SIMULATED DATA (Not actual hardware sensor readings)\","
                << "\"record\":{"
                << "\"simId\":\"" << escapeJson(rec.simId) << "\","
                << "\"batteryId\":\"" << escapeJson(rec.batteryId) << "\","
                << "\"mode\":\"" << escapeJson(rec.mode) << "\","
                << "\"cycles\":" << rec.cycles << ","
                << "\"startSoc\":" << rec.startSoc << ","
                << "\"endSoc\":" << rec.endSoc << ","
                << "\"endVoltage\":" << rec.endVoltage << ","
                << "\"endTemp\":" << rec.endTemp << ","
                << "\"endSoh\":" << rec.endSoh << ","
                << "\"status\":\"" << escapeJson(rec.status) << "\","
                << "\"timestamp\":\"" << escapeJson(rec.timestamp) << "\""
                << "},\"steps\":[";
            for (size_t i = 0; i < steps.size(); ++i) {
                if (i > 0) oss << ",";
                const SimulationStep& st = steps[i];
                oss << "{\"cycle\":" << st.cycle << ","
                    << "\"soc\":" << st.soc << ","
                    << "\"voltage\":" << st.voltage << ","
                    << "\"temperature\":" << st.temperature << ","
                    << "\"soh\":" << st.soh << ","
                    << "\"status\":\"" << escapeJson(st.status) << "\"}";
            }
            oss << "]}";
            return oss.str();
        }

        // 10. Alerts
        if (method == "GET" && path == "/api/alerts") {
            std::string sev = query.count("severity") ? query.at("severity") : "";
            if (sev == "All") sev = "";
            std::vector<AlertRecord> alerts = manager.getAlertManager().getAllAlerts(sev);
            std::ostringstream oss;
            oss << "{\"activeCount\":" << manager.getAlertManager().getActiveAlertCount() << ",\"alerts\":[";
            for (size_t i = 0; i < alerts.size(); ++i) {
                if (i > 0) oss << ",";
                const AlertRecord& a = alerts[i];
                oss << "{\"alertId\":\"" << escapeJson(a.alertId) << "\","
                    << "\"batteryId\":\"" << escapeJson(a.batteryId) << "\","
                    << "\"message\":\"" << escapeJson(a.message) << "\","
                    << "\"severity\":\"" << escapeJson(a.severity) << "\","
                    << "\"acknowledged\":" << (a.acknowledged ? "true" : "false") << ","
                    << "\"timestamp\":\"" << escapeJson(a.timestamp) << "\"}";
            }
            oss << "]}";
            return oss.str();
        }

        if (method == "POST" && path == "/api/alerts/acknowledge") {
            std::map<std::string, std::string> data = parseFlatJson(body);
            std::string alertId = data["alertId"];
            if (!manager.getAlertManager().acknowledgeAlert(alertId)) {
                statusCode = 404;
                return buildJsonError("Alert not found: " + alertId);
            }
            fileManager.saveAlerts(manager);
            return "{\"message\":\"Alert acknowledged\"}";
        }

        if (method == "POST" && path == "/api/alerts/clear") {
            int removed = manager.getAlertManager().clearAcknowledged();
            fileManager.saveAlerts(manager);
            return "{\"message\":\"Cleared acknowledged alerts\",\"removed\":" + std::to_string(removed) + "}";
        }

        // 11. Data Management
        if (method == "GET" && path == "/api/data/status") {
            std::vector<CsvFileStatus> files = fileManager.getCsvStatusList();
            std::ostringstream oss;
            oss << "{\"files\":[";
            for (size_t i = 0; i < files.size(); ++i) {
                if (i > 0) oss << ",";
                const CsvFileStatus& f = files[i];
                oss << "{\"name\":\"" << escapeJson(f.name) << "\","
                    << "\"path\":\"" << escapeJson(f.path) << "\","
                    << "\"exists\":" << (f.exists ? "true" : "false") << ","
                    << "\"validHeader\":" << (f.validHeader ? "true" : "false") << ","
                    << "\"recordCount\":" << f.recordCount << ","
                    << "\"statusMessage\":\"" << escapeJson(f.statusMessage) << "\"}";
            }
            oss << "]}";
            return oss.str();
        }

        if (method == "POST" && path == "/api/data/save") {
            fileManager.saveAll(manager);
            return "{\"message\":\"All CSV files saved successfully\"}";
        }

        if (method == "POST" && path == "/api/data/reload") {
            fileManager.loadAll(manager);
            return "{\"message\":\"CSV data reloaded\"}";
        }

        // 12. Reports
        if (method == "GET" && path == "/api/reports") {
            std::string type = query.count("type") ? query.at("type") : "fleet";
            std::string id = query.count("id") ? query.at("id") : "";
            std::string content;
            std::string filename;
            if (type == "battery" && !id.empty()) {
                content = reportGen.generateBatteryReport(manager, id);
                filename = "battery_report_" + id + ".txt";
            } else {
                content = reportGen.generateFleetReport(manager);
                filename = "fleet_health_report.txt";
            }
            reportGen.saveReportToFile(fileManager.getDataDir() + "/" + filename, content);
            return "{\"filename\":\"" + escapeJson(filename) + "\","
                   "\"generatedAt\":\"" + escapeJson(getCurrentTimestamp()) + "\","
                   "\"content\":\"" + escapeJson(content) + "\"}";
        }

        // 13. Settings (Thresholds)
        if (method == "GET" && path == "/api/settings") {
            const HealthThresholds& t = manager.getThresholds();
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(1);
            oss << "{"
                << "\"minHealthySOH\":" << t.minHealthySOH << ","
                << "\"minWarningSOH\":" << t.minWarningSOH << ","
                << "\"minHealthySOC\":" << t.minHealthySOC << ","
                << "\"minWarningSOC\":" << t.minWarningSOC << ","
                << "\"maxHealthyTemp\":" << t.maxHealthyTemp << ","
                << "\"maxWarningTemp\":" << t.maxWarningTemp << ","
                << "\"voltageTolerancePct\":" << t.voltageTolerancePct
                << "}";
            return oss.str();
        }

        if (method == "POST" && path == "/api/settings") {
            std::map<std::string, std::string> data = parseFlatJson(body);
            HealthThresholds t = manager.getThresholds();
            if (data.count("minHealthySOH")) t.minHealthySOH = std::stod(data["minHealthySOH"]);
            if (data.count("minWarningSOH")) t.minWarningSOH = std::stod(data["minWarningSOH"]);
            if (data.count("minHealthySOC")) t.minHealthySOC = std::stod(data["minHealthySOC"]);
            if (data.count("minWarningSOC")) t.minWarningSOC = std::stod(data["minWarningSOC"]);
            if (data.count("maxHealthyTemp")) t.maxHealthyTemp = std::stod(data["maxHealthyTemp"]);
            if (data.count("maxWarningTemp")) t.maxWarningTemp = std::stod(data["maxWarningTemp"]);
            if (data.count("voltageTolerancePct")) t.voltageTolerancePct = std::stod(data["voltageTolerancePct"]);

            manager.setThresholds(t);
            fileManager.saveAll(manager);
            return "{\"message\":\"Thresholds updated and fleet re-evaluated\"}";
        }

        statusCode = 404;
        return buildJsonError("API endpoint not found: " + method + " " + path);

    } catch (const BatteryNotFoundException& ex) {
        statusCode = 404;
        return buildJsonError(ex.what());
    } catch (const InvalidInputException& ex) {
        statusCode = 400;
        return buildJsonError(ex.what());
    } catch (const BatterySystemException& ex) {
        statusCode = 500;
        return buildJsonError(ex.what());
    } catch (const std::exception& ex) {
        statusCode = 400;
        return buildJsonError(std::string("Request error: ") + ex.what());
    }
}

std::string HttpServer::handleRequest(const std::string& method,
                                      const std::string& fullPath,
                                      const std::string& body,
                                      int& statusCode,
                                      std::string& contentType) {
    if (method == "OPTIONS") {
        statusCode = 204;
        contentType = "text/plain";
        return "";
    }

    std::string path = fullPath;
    std::map<std::string, std::string> query;
    size_t qPos = fullPath.find('?');
    if (qPos != std::string::npos) {
        path = fullPath.substr(0, qPos);
        query = parseQueryString(fullPath.substr(qPos + 1));
    }

    if (path == "/favicon.ico") {
        statusCode = 204;
        contentType = "image/x-icon";
        return "";
    }

    if (path.rfind("/api/", 0) == 0) {
        contentType = "application/json; charset=utf-8";
        std::string apiMethod = (method == "HEAD") ? "GET" : method;
        return handleApiRequest(apiMethod, path, query, body, statusCode);
    }

    return serveStaticFile(path, statusCode, contentType);
}

#ifdef _WIN32
static void openLocalBrowser(const std::string& url) {
    if (std::getenv("NO_BROWSER") != nullptr || std::getenv("PORT") != nullptr) {
        return;
    }
    HINSTANCE res = ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(res) <= 32) {
        std::string cmd = "cmd /c start \"\" \"" + url + "\"";
        std::system(cmd.c_str());
    }
}
#endif

void HttpServer::start() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw FileOperationException("WSAStartup failed.");
    }
#endif

    SocketType serverSocket = INVALID_SOCK;
    int boundPort = -1;
    bool allowFallback = (std::getenv("PORT") == nullptr);
    int maxPort = allowFallback ? (port > 8090 ? port + 10 : 8090) : port;

    for (int candidatePort = port; candidatePort <= maxPort; ++candidatePort) {
        SocketType s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == INVALID_SOCK) {
            continue;
        }

        int opt = 1;
#ifdef _WIN32
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&opt), sizeof(opt));
#else
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
#endif

        sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(static_cast<u_short>(candidatePort));

        if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCK_ERR) {
            CLOSE_SOCKET(s);
            if (!allowFallback) {
                break;
            }
            if (candidatePort < 8080) {
                candidatePort = 8080; // Next iteration tests 8081..8090
            }
            continue;
        }

        if (listen(s, SOMAXCONN) == SOCK_ERR) {
            CLOSE_SOCKET(s);
            continue;
        }

        serverSocket = s;
        boundPort = candidatePort;
        break;
    }

    if (serverSocket == INVALID_SOCK || boundPort < 0) {
#ifdef _WIN32
        WSACleanup();
#endif
        throw FileOperationException("Failed to bind port " + std::to_string(port) + " (and fallback ports 8081-8090).");
    }

    if (boundPort != port) {
        std::cout << "[Notice] Port " << port << " was occupied; bound to fallback port " << boundPort << ".\n";
        port = boundPort;
    }

    std::string localUrl = "http://127.0.0.1:" + std::to_string(port) + "/";
    running = true;
    std::cout << "=========================================================\n";
    std::cout << " EV Battery Health Monitoring System (C++17 Backend)\n";
    std::cout << " Local Browser URL : " << localUrl << "\n";
    std::cout << " Listening Address : http://0.0.0.0:" << port << "\n";
    std::cout << " Press Ctrl+C to stop the server.\n";
    std::cout << "=========================================================\n";

#ifdef _WIN32
    openLocalBrowser(localUrl);
#endif

    while (running) {
        SocketType clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket == INVALID_SOCK) {
            continue;
        }

        // Prevent slow/idle preconnect sockets from blocking the server loop
#ifdef _WIN32
        DWORD rcvTimeoutMs = 3000;
        DWORD sndTimeoutMs = 5000;
        setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&rcvTimeoutMs), sizeof(rcvTimeoutMs));
        setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&sndTimeoutMs), sizeof(sndTimeoutMs));
#else
        struct timeval rcvTv;
        rcvTv.tv_sec = 3;
        rcvTv.tv_usec = 0;
        struct timeval sndTv;
        sndTv.tv_sec = 5;
        sndTv.tv_usec = 0;
        setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&rcvTv), sizeof(rcvTv));
        setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&sndTv), sizeof(sndTv));
#endif

        std::string rawRequest;
        char buffer[4096];
        int bytesRead = 0;
        size_t headerEnd = std::string::npos;

        // Read until HTTP headers are complete
        while ((bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
            rawRequest.append(buffer, static_cast<size_t>(bytesRead));
            headerEnd = rawRequest.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                break;
            }
            if (rawRequest.size() > 65536) break;
        }

        if (headerEnd == std::string::npos) {
            CLOSE_SOCKET(clientSocket);
            continue;
        }

        std::string headerPart = rawRequest.substr(0, headerEnd);
        std::string bodyPart = rawRequest.substr(headerEnd + 4);

        // Parse Content-Length if present
        size_t contentLength = 0;
        std::istringstream hStream(headerPart);
        std::string requestLine;
        std::getline(hStream, requestLine);
        if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();

        std::string headerLine;
        while (std::getline(hStream, headerLine)) {
            if (!headerLine.empty() && headerLine.back() == '\r') headerLine.pop_back();
            std::string lowerLine = headerLine;
            for (size_t k = 0; k < lowerLine.size(); ++k) {
                lowerLine[k] = static_cast<char>(std::tolower(static_cast<unsigned char>(lowerLine[k])));
            }
            if (lowerLine.rfind("content-length:", 0) == 0) {
                contentLength = static_cast<size_t>(std::strtoul(headerLine.substr(15).c_str(), nullptr, 10));
            }
        }

        while (bodyPart.size() < contentLength) {
            bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
            if (bytesRead <= 0) break;
            bodyPart.append(buffer, static_cast<size_t>(bytesRead));
        }
        if (bodyPart.size() > contentLength && contentLength > 0) {
            bodyPart.resize(contentLength);
        }

        std::istringstream reqLineStream(requestLine);
        std::string method, fullPath;
        reqLineStream >> method >> fullPath;

        int statusCode = 200;
        std::string contentType = "text/plain";
        std::string responseBody = handleRequest(method, fullPath, bodyPart, statusCode, contentType);

        std::string statusText = "OK";
        if (statusCode == 201) statusText = "Created";
        else if (statusCode == 204) statusText = "No Content";
        else if (statusCode == 400) statusText = "Bad Request";
        else if (statusCode == 403) statusText = "Forbidden";
        else if (statusCode == 404) statusText = "Not Found";
        else if (statusCode == 500) statusText = "Internal Server Error";

        std::ostringstream resp;
        resp << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
             << "Content-Type: " << contentType << "\r\n"
             << "Content-Length: " << responseBody.size() << "\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
             << "Access-Control-Allow-Headers: Content-Type\r\n"
             << "Connection: close\r\n\r\n"
             << responseBody;

        std::string respStr = resp.str();
        if (method == "HEAD") {
            size_t hdrEnd = respStr.find("\r\n\r\n");
            if (hdrEnd != std::string::npos) {
                respStr = respStr.substr(0, hdrEnd + 4);
            }
        }
        size_t totalSent = 0;
        while (totalSent < respStr.size()) {
            int sent = send(clientSocket, respStr.data() + totalSent,
                            static_cast<int>(respStr.size() - totalSent), 0);
            if (sent <= 0) break;
            totalSent += static_cast<size_t>(sent);
        }

        CLOSE_SOCKET(clientSocket);
    }

    CLOSE_SOCKET(serverSocket);
#ifdef _WIN32
    WSACleanup();
#endif
}
