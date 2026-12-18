#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include "BatteryManager.h"
#include "FileManager.h"
#include "HttpServer.h"
#include "Exceptions.h"

namespace {

bool fileExists(const std::string& path) {
    std::ifstream in(path.c_str());
    return in.is_open();
}

std::string getExecutableDir(const char* argv0) {
    if (argv0 == nullptr) return "";
    std::string full(argv0);
    size_t pos = full.find_last_of("/\\");
    if (pos == std::string::npos) return "";
    return full.substr(0, pos);
}

std::string resolveDirectory(const std::string& baseName, const std::string& markerFile, const std::string& exeDir) {
    std::vector<std::string> candidates;
    candidates.push_back(baseName);
    candidates.push_back("../" + baseName);
    candidates.push_back("../../" + baseName);
    if (!exeDir.empty()) {
        candidates.push_back(exeDir + "/" + baseName);
        candidates.push_back(exeDir + "/../" + baseName);
    }

    for (size_t i = 0; i < candidates.size(); ++i) {
        if (fileExists(candidates[i] + "/" + markerFile)) {
            return candidates[i];
        }
    }
    return baseName;
}

} // namespace

int main(int argc, char* argv[]) {
    int port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        port = std::stoi(envPort);
    }

    std::string exeDir = getExecutableDir(argc > 0 ? argv[0] : nullptr);

    std::string dataDir = "data";
    bool customDataDir = false;
    if (const char* envData = std::getenv("DATA_DIR")) {
        dataDir = envData;
        customDataDir = true;
    }

    std::string frontendDir = "frontend";
    bool customFrontendDir = false;

    // Optional CLI args: ev_monitor.exe [port] [dataDir] [frontendDir]
    if (argc >= 2) {
        port = std::stoi(argv[1]);
    }
    if (argc >= 3) {
        dataDir = argv[2];
        customDataDir = true;
    }
    if (argc >= 4) {
        frontendDir = argv[3];
        customFrontendDir = true;
    }

    if (!customDataDir) {
        dataDir = resolveDirectory("data", "batteries.csv", exeDir);
    }
    if (!customFrontendDir) {
        frontendDir = resolveDirectory("frontend", "index.html", exeDir);
    }

    try {
        BatteryManager manager;
        FileManager fileManager(dataDir);

        std::cout << "[Init] Using data directory     : " << dataDir << "\n";
        std::cout << "[Init] Using frontend directory : " << frontendDir << "\n";
        std::cout << "[Init] Loading CSV datasets from '" << dataDir << "'...\n";
        try {
            fileManager.loadAll(manager);
            std::cout << "[Init] Loaded " << manager.getCount() << " batteries, "
                      << manager.getMonitor().getHistoryCount() << " monitoring records, "
                      << manager.getAlertManager().getAllAlerts().size() << " alerts, "
                      << manager.getSimulationHistory().size() << " simulations.\n";
        } catch (const BatterySystemException& ex) {
            std::cerr << "[Warning] Initial CSV load notice: " << ex.what() << "\n";
            std::cerr << "[Init] Starting with available records.\n";
        }

        HttpServer server(port, frontendDir, manager, fileManager);
        server.start();
    } catch (const std::exception& ex) {
        std::cerr << "[Fatal Error] " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
