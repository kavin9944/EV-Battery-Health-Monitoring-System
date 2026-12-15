#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <map>
#include "BatteryManager.h"
#include "FileManager.h"
#include "ReportGenerator.h"

/**
 * Pure C++17 Local HTTP Server using Winsock2 (no external frameworks).
 * Serves static frontend assets and exposes JSON REST endpoints backed by C++17 logic.
 */
class HttpServer {
private:
    int port;
    std::string frontendDir;
    BatteryManager& manager;
    FileManager& fileManager;
    ReportGenerator reportGen;
    bool running;

    std::string handleRequest(const std::string& method,
                              const std::string& fullPath,
                              const std::string& body,
                              int& statusCode,
                              std::string& contentType);

    std::string handleApiRequest(const std::string& method,
                                 const std::string& path,
                                 const std::map<std::string, std::string>& query,
                                 const std::string& body,
                                 int& statusCode);

    std::string serveStaticFile(const std::string& path,
                                int& statusCode,
                                std::string& contentType) const;

    static std::string getMimeType(const std::string& path);
    static std::string urlDecode(const std::string& str);
    static std::map<std::string, std::string> parseQueryString(const std::string& qs);
    static std::map<std::string, std::string> parseFlatJson(const std::string& json);

    static std::string batteryToJson(const Battery* b);
    static std::string buildJsonError(const std::string& message);

public:
    HttpServer(int port,
               const std::string& frontendDir,
               BatteryManager& manager,
               FileManager& fileManager);

    void start();
    void stop();
};

#endif // HTTP_SERVER_H
