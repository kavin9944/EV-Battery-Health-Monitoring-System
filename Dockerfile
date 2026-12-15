FROM gcc:13-bookworm AS builder

WORKDIR /app
COPY backend/ ./backend/

RUN g++ -std=c++17 -O2 -Wall -Wextra -pedantic -static-libstdc++ -static-libgcc \
    backend/main.cpp \
    backend/Battery.cpp \
    backend/BatteryAnalyzer.cpp \
    backend/BatteryMonitor.cpp \
    backend/AlertManager.cpp \
    backend/BatteryManager.cpp \
    backend/FileManager.cpp \
    backend/ReportGenerator.cpp \
    backend/HttpServer.cpp \
    -o ev_monitor

FROM debian:bookworm-slim

WORKDIR /app
COPY --from=builder /app/ev_monitor ./ev_monitor
COPY data/ ./data/
COPY frontend/ ./frontend/

EXPOSE 8080
CMD ["./ev_monitor"]
