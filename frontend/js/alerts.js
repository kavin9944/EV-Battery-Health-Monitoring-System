/* Alerts, Data Management, Reports & Settings Modules */
const AlertsView = {
    severity: "All",

    async render(container) {
        const res = await Api.getAlerts(this.severity);
        const alerts = res.alerts || [];

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Alert Management</h1>
                    <p>Active and historical battery threshold alerts from C++ AlertManager</p>
                </div>
            </div>

            <div class="card">
                <div class="toolbar">
                    <select id="alert-sev-filter">
                        <option value="All">All Severities</option>
                        <option value="Critical">Critical Only</option>
                        <option value="Warning">Warning Only</option>
                    </select>
                    <span class="badge neutral">${res.activeCount} Active Alerts</span>
                    <div class="spacer"></div>
                    <button class="btn" id="alert-clear-btn">Clear Acknowledged</button>
                </div>
            </div>

            <div class="table-wrap">
                <table>
                    <thead>
                        <tr>
                            <th>Alert ID</th>
                            <th>Battery ID</th>
                            <th>Severity</th>
                            <th>Message</th>
                            <th>Timestamp</th>
                            <th>State</th>
                            <th>Action</th>
                        </tr>
                    </thead>
                    <tbody>
                        ${alerts.length === 0 ? `<tr><td colspan="7" style="text-align:center; color:var(--text-muted);">No alerts match filter.</td></tr>` :
                        alerts.map(a => `
                            <tr>
                                <td><code>${UI.esc(a.alertId)}</code></td>
                                <td><strong>${UI.esc(a.batteryId)}</strong></td>
                                <td>${UI.badge(a.severity)}</td>
                                <td style="white-space:normal; min-width:240px;">${UI.esc(a.message)}</td>
                                <td style="color:var(--text-muted);">${UI.esc(a.timestamp)}</td>
                                <td>${a.acknowledged ? `<span class="badge neutral">Acknowledged</span>` : `<span class="badge critical">Active</span>`}</td>
                                <td>
                                    ${a.acknowledged ? "—" : `<button class="btn small secondary" data-ack="${UI.esc(a.alertId)}">Acknowledge</button>`}
                                </td>
                            </tr>
                        `).join("")}
                    </tbody>
                </table>
            </div>
        `;

        const sel = document.getElementById("alert-sev-filter");
        sel.value = this.severity;
        sel.onchange = (e) => {
            this.severity = e.target.value;
            this.render(container);
        };

        document.getElementById("alert-clear-btn").onclick = async () => {
            const r = await Api.clearAcknowledgedAlerts();
            UI.toast(`Cleared ${r.removed} acknowledged alerts`, "info");
            this.render(container);
            App.refreshBadges();
        };

        container.querySelectorAll("[data-ack]").forEach(btn => {
            btn.onclick = async () => {
                await Api.acknowledgeAlert(btn.dataset.ack);
                UI.toast(`Acknowledged ${btn.dataset.ack}`, "info");
                this.render(container);
                App.refreshBadges();
            };
        });
    }
};

const DataView = {
    async render(container) {
        const res = await Api.getDataStatus();
        const files = res.files || [];

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Data Management</h1>
                    <p>Inspect CSV file integrity, record counts, and trigger C++ persistence</p>
                </div>
            </div>

            <div class="card">
                <div class="card-header">
                    <div>
                        <h3 class="card-title">CSV Persistence &amp; File Validation</h3>
                        <p class="card-subtitle">Managed by C++ FileManager using ifstream, ofstream, and fstream</p>
                    </div>
                    <div style="display:flex; gap:8px;">
                        <button class="btn" id="data-reload-btn">↻ Reload from CSV</button>
                        <button class="btn primary" id="data-save-btn">Save All to CSV</button>
                    </div>
                </div>
                <div class="table-wrap">
                    <table>
                        <thead>
                            <tr>
                                <th>File Name</th>
                                <th>Relative Path</th>
                                <th>Exists</th>
                                <th>Header Valid</th>
                                <th class="num">Records</th>
                                <th>Status</th>
                            </tr>
                        </thead>
                        <tbody>
                            ${files.map(f => `
                                <tr>
                                    <td><code>${UI.esc(f.name)}</code></td>
                                    <td style="color:var(--text-muted);">${UI.esc(f.path)}</td>
                                    <td>${f.exists ? "Yes" : "No"}</td>
                                    <td>${f.validHeader ? "Yes" : "No"}</td>
                                    <td class="num">${f.recordCount}</td>
                                    <td>${UI.badge(f.statusMessage === "Valid" ? "Healthy" : "Critical")}</td>
                                </tr>
                            `).join("")}
                        </tbody>
                    </table>
                </div>
            </div>
        `;

        document.getElementById("data-save-btn").onclick = async () => {
            await Api.saveAllCsv();
            UI.toast("Saved all datasets to CSV", "info");
            this.render(container);
        };

        document.getElementById("data-reload-btn").onclick = async () => {
            await Api.reloadAllCsv();
            UI.toast("Reloaded datasets from CSV", "info");
            this.render(container);
            App.refreshBadges();
        };
    }
};

const ReportsView = {
    currentReport: null,

    async render(container) {
        const batRes = await Api.getBatteries();
        const batteries = batRes.batteries || [];

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Diagnostic Reports</h1>
                    <p>Generate and download fleet or individual pack reports from C++ ReportGenerator</p>
                </div>
            </div>

            <div class="card">
                <div class="toolbar">
                    <select id="rep-type">
                        <option value="fleet">Overall Fleet Health Report</option>
                        <option value="battery">Individual Battery Diagnostic Report</option>
                    </select>
                    <select id="rep-battery" style="display:none;">
                        ${batteries.map(b => `<option value="${UI.esc(b.id)}">${UI.esc(b.id)} — ${UI.esc(b.name)}</option>`).join("")}
                    </select>
                    <button class="btn primary" id="rep-gen-btn">Generate C++ Report</button>
                    <div class="spacer"></div>
                    <button class="btn secondary" id="rep-dl-btn" disabled>Download .TXT</button>
                </div>
            </div>

            <div class="card">
                <div class="card-header">
                    <h3 class="card-title" id="rep-title">Report Preview</h3>
                    <span class="card-subtitle" id="rep-meta">Click Generate to build report via C++ ReportGenerator</span>
                </div>
                <pre class="report-pre" id="rep-preview">Select a report type and click "Generate C++ Report".</pre>
            </div>
        `;

        const typeSel = document.getElementById("rep-type");
        const batSel = document.getElementById("rep-battery");
        typeSel.onchange = () => {
            batSel.style.display = typeSel.value === "battery" ? "inline-block" : "none";
        };

        const loadReport = async () => {
            const rep = await Api.getReport(typeSel.value, batSel.value);
            this.currentReport = rep;
            document.getElementById("rep-title").textContent = rep.filename;
            document.getElementById("rep-meta").textContent = `Generated at ${rep.generatedAt} (saved in data/)`;
            document.getElementById("rep-preview").textContent = rep.content;
            document.getElementById("rep-dl-btn").disabled = false;
        };

        document.getElementById("rep-gen-btn").onclick = loadReport;
        document.getElementById("rep-dl-btn").onclick = () => {
            if (!this.currentReport) return;
            const blob = new Blob([this.currentReport.content], { type: "text/plain;charset=utf-8" });
            const url = URL.createObjectURL(blob);
            const a = document.createElement("a");
            a.href = url;
            a.download = this.currentReport.filename;
            a.click();
            URL.revokeObjectURL(url);
        };

        await loadReport();
    }
};

const SettingsView = {
    async render(container) {
        const s = await Api.getSettings();
        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Threshold Settings</h1>
                    <p>Configure C++17 health &amp; alert thresholds across the fleet</p>
                </div>
            </div>

            <div class="card">
                <div class="card-header">
                    <div>
                        <h3 class="card-title">Configurable Health &amp; Alert Thresholds</h3>
                        <p class="card-subtitle">Updating thresholds triggers immediate C++ re-evaluation across all battery packs</p>
                    </div>
                </div>
                <form id="settings-form" class="form-grid">
                    <label class="field">Min Healthy SOH (%)
                        <input name="minHealthySOH" type="number" step="0.5" value="${s.minHealthySOH}" required>
                    </label>
                    <label class="field">Min Warning SOH (%)
                        <input name="minWarningSOH" type="number" step="0.5" value="${s.minWarningSOH}" required>
                    </label>
                    <label class="field">Min Healthy SOC (%)
                        <input name="minHealthySOC" type="number" step="0.5" value="${s.minHealthySOC}" required>
                    </label>
                    <label class="field">Min Warning SOC (%)
                        <input name="minWarningSOC" type="number" step="0.5" value="${s.minWarningSOC}" required>
                    </label>
                    <label class="field">Max Healthy Temp (°C)
                        <input name="maxHealthyTemp" type="number" step="0.5" value="${s.maxHealthyTemp}" required>
                    </label>
                    <label class="field">Max Warning Temp (°C)
                        <input name="maxWarningTemp" type="number" step="0.5" value="${s.maxWarningTemp}" required>
                    </label>
                    <label class="field">Voltage Tolerance (%)
                        <input name="voltageTolerancePct" type="number" step="0.5" value="${s.voltageTolerancePct}" required>
                    </label>
                </form>
                <div style="margin-top:16px; display:flex; justify-content:flex-end;">
                    <button class="btn primary" id="settings-save-btn">Save &amp; Re-evaluate Fleet</button>
                </div>
            </div>
        `;

        document.getElementById("settings-save-btn").onclick = async () => {
            const fd = new FormData(document.getElementById("settings-form"));
            const payload = {};
            fd.forEach((v, k) => { payload[k] = Number(v); });
            try {
                await Api.saveSettings(payload);
                UI.toast("Thresholds updated and fleet re-evaluated", "info");
                App.refreshBadges();
            } catch (err) {
                UI.toast(err.message, "error");
            }
        };
    }
};
