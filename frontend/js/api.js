/* API & Shared UI Helpers (Zero business logic; all calculations come from C++17 backend) */
const Api = {
    async request(url, options = {}) {
        const base = (window.EV_API_BASE || "").replace(/\/+$/, "");
        const method = (options.method || "GET").toUpperCase();
        const maxAttempts = method === "GET" ? 3 : 1;

        for (let attempt = 1; attempt <= maxAttempts; attempt++) {
            const res = await fetch(base + url, {
                headers: { "Content-Type": "application/json" },
                ...options
            });
            const data = await res.json().catch(() => ({}));
            if (res.ok) {
                return data;
            }
            if ((res.status === 502 || res.status === 503 || res.status === 504) && attempt < maxAttempts) {
                await new Promise(r => setTimeout(r, 2500));
                continue;
            }
            throw new Error(data.error || `HTTP ${res.status} (Backend unavailable or waking up)`);
        }
    },

    getHealth() { return this.request("/api/health"); },
    getDashboard() { return this.request("/api/dashboard"); },
    getBatteries(params = {}) {
        const qs = new URLSearchParams(params).toString();
        return this.request(`/api/batteries${qs ? "?" + qs : ""}`);
    },
    addBattery(payload) {
        return this.request("/api/batteries", { method: "POST", body: JSON.stringify(payload) });
    },
    updateBattery(id, payload) {
        return this.request(`/api/batteries/${encodeURIComponent(id)}`, { method: "PUT", body: JSON.stringify(payload) });
    },
    deleteBattery(id) {
        return this.request(`/api/batteries/${encodeURIComponent(id)}`, { method: "DELETE" });
    },
    undoDelete() {
        return this.request("/api/batteries/undo", { method: "POST", body: "{}" });
    },
    getAnalysis(id = "") {
        return this.request(`/api/analysis${id ? "?id=" + encodeURIComponent(id) : ""}`);
    },
    getMonitoring(batteryId = "") {
        return this.request(`/api/monitoring${batteryId ? "?batteryId=" + encodeURIComponent(batteryId) : ""}`);
    },
    captureSnapshot(batteryId = "ALL") {
        return this.request("/api/monitoring/snapshot", { method: "POST", body: JSON.stringify({ batteryId }) });
    },
    getSimulationHistory() { return this.request("/api/simulation"); },
    runSimulation(payload) {
        return this.request("/api/simulation", { method: "POST", body: JSON.stringify(payload) });
    },
    getAlerts(severity = "") {
        return this.request(`/api/alerts${severity ? "?severity=" + encodeURIComponent(severity) : ""}`);
    },
    acknowledgeAlert(alertId) {
        return this.request("/api/alerts/acknowledge", { method: "POST", body: JSON.stringify({ alertId }) });
    },
    clearAcknowledgedAlerts() {
        return this.request("/api/alerts/clear", { method: "POST", body: "{}" });
    },
    getDataStatus() { return this.request("/api/data/status"); },
    saveAllCsv() { return this.request("/api/data/save", { method: "POST", body: "{}" }); },
    reloadAllCsv() { return this.request("/api/data/reload", { method: "POST", body: "{}" }); },
    getReport(type = "fleet", id = "") {
        const qs = new URLSearchParams({ type, id }).toString();
        return this.request(`/api/reports?${qs}`);
    },
    getSettings() { return this.request("/api/settings"); },
    saveSettings(payload) {
        return this.request("/api/settings", { method: "POST", body: JSON.stringify(payload) });
    }
};

const UI = {
    esc(str) {
        return String(str ?? "")
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;");
    },

    badge(status) {
        const s = String(status || "Unknown").toLowerCase();
        const cls = s === "healthy" ? "healthy" : s === "warning" ? "warning" : s === "critical" ? "critical" : "neutral";
        return `<span class="badge ${cls}">${this.esc(status)}</span>`;
    },

    metricBar(value, mode = "auto") {
        const v = Math.max(0, Math.min(100, Number(value) || 0));
        let cls = "";
        if (mode === "soc") {
            cls = v < 20 ? "crit" : v < 30 ? "warn" : "blue";
        } else {
            cls = v < 70 ? "crit" : v < 80 ? "warn" : "";
        }
        return `
            <div class="metric-bar-wrap">
                <div class="metric-bar ${cls}"><span style="width:${v.toFixed(1)}%"></span></div>
                <span>${v.toFixed(1)}%</span>
            </div>
        `;
    },

    toast(message, type = "info") {
        const root = document.getElementById("toast-root");
        const el = document.createElement("div");
        el.className = `toast ${type}`;
        el.textContent = message;
        root.appendChild(el);
        setTimeout(() => el.remove(), 3400);
    },

    openModal(title, bodyHtml, footerHtml) {
        const root = document.getElementById("modal-root");
        root.innerHTML = `
            <div class="modal-card">
                <div class="modal-head">
                    <h3>${this.esc(title)}</h3>
                    <button class="icon-btn" id="modal-close-btn" aria-label="Close">&times;</button>
                </div>
                <div class="modal-body">${bodyHtml}</div>
                <div class="modal-foot">${footerHtml}</div>
            </div>
        `;
        root.classList.remove("hidden");
        document.getElementById("modal-close-btn").onclick = () => this.closeModal();
        root.onclick = (e) => { if (e.target === root) this.closeModal(); };
    },

    closeModal() {
        const root = document.getElementById("modal-root");
        root.classList.add("hidden");
        root.innerHTML = "";
    }
};
