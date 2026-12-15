#include <iostream>
#include <string>
#include <cstdlib>
#include "BatteryManager.h"
#include "FileManager.h"
#include "HttpServer.h"
#include "Exceptions.h"

int main(int argc, char* argv[]) {
    int port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        port = std::stoi(envPort);
    }

    std::string dataDir = "data";
    if (const char* envData = std::getenv("DATA_DIR")) {
        dataDir = envData;
    }

    std::string frontendDir = "frontend";

    // Optional CLI args: ev_monitor.exe [port] [dataDir] [frontendDir]
    if (argc >= 2) {
        port = std::stoi(argv[1]);
    }
    if (argc >= 3) {
        dataDir = argv[2];
    }
    if (argc >= 4) {
        frontendDir = argv[3];
    }

    try {
        BatteryManager manager;
        FileManager fileManager(dataDir);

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
