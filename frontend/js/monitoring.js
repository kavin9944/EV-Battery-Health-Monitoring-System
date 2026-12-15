/* Monitoring & Analytics Modules */
const MonitoringView = {
    async render(container) {
        const [batRes, monRes] = await Promise.all([Api.getBatteries(), Api.getMonitoring()]);
        const batteries = batRes.batteries || [];
        const counts = monRes.counts || { healthy: 0, warning: 0, critical: 0 };
        const history = monRes.history || [];

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Live Telemetry Monitoring</h1>
                    <p>Capture snapshots and inspect historical pack telemetry</p>
                </div>
            </div>

            <section class="kpi-grid-4">
                <div class="kpi-card">
                    <span class="kpi-label">Total Snapshots</span>
                    <span class="kpi-value teal">${history.length}</span>
                    <span class="kpi-sub">Stored in C++ std::list</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Healthy Readings</span>
                    <span class="kpi-value healthy">${counts.healthy}</span>
                    <span class="kpi-sub">Nominal limits</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Warning Readings</span>
                    <span class="kpi-value warning">${counts.warning}</span>
                    <span class="kpi-sub">Approaching thresholds</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Critical Readings</span>
                    <span class="kpi-value critical">${counts.critical}</span>
                    <span class="kpi-sub">Immediate attention</span>
                </div>
            </section>

            <div class="card">
                <div class="toolbar">
                    <select id="mon-pack-filter">
                        <option value="">All Battery Packs</option>
                        ${batteries.map(b => `<option value="${UI.esc(b.id)}">${UI.esc(b.id)} — ${UI.esc(b.name)}</option>`).join("")}
                    </select>
                    <div class="spacer"></div>
                    <button class="btn secondary" id="mon-snap-selected">Capture Selected Snapshot</button>
                    <button class="btn primary" id="mon-snap-all">Capture Fleet Snapshot</button>
                </div>
            </div>

            <div class="table-wrap" id="mon-table-wrap"></div>
        `;

        const renderRows = (rows) => {
            const wrap = document.getElementById("mon-table-wrap");
            if (rows.length === 0) {
                wrap.innerHTML = `<div style="padding:26px; text-align:center; color:var(--text-secondary);">No monitoring records found.</div>`;
                return;
            }
            wrap.innerHTML = `
                <table>
                    <thead>
                        <tr>
                            <th>Record ID</th>
                            <th>Battery ID</th>
                            <th class="num">Voltage</th>
                            <th class="num">Temp</th>
                            <th class="num">Capacity</th>
                            <th class="num">SOC</th>
                            <th class="num">SOH</th>
                            <th>Status</th>
                            <th>Timestamp</th>
                        </tr>
                    </thead>
                    <tbody>
                        ${rows.map(r => `
                            <tr>
                                <td><code>${UI.esc(r.recordId)}</code></td>
                                <td><strong>${UI.esc(r.batteryId)}</strong></td>
                                <td class="num">${Number(r.voltage).toFixed(1)} V</td>
                                <td class="num">${Number(r.temperature).toFixed(1)} °C</td>
                                <td class="num">${Number(r.capacity).toFixed(1)} kWh</td>
                                <td class="num">${Number(r.soc).toFixed(1)}%</td>
                                <td class="num">${Number(r.soh).toFixed(1)}%</td>
                                <td>${UI.badge(r.status)}</td>
                                <td style="color:var(--text-secondary);">${UI.esc(r.timestamp)}</td>
                            </tr>
                        `).join("")}
                    </tbody>
                </table>
            `;
        };

        renderRows(history);

        document.getElementById("mon-pack-filter").onchange = async (e) => {
            const res = await Api.getMonitoring(e.target.value);
            renderRows(res.history || []);
        };

        document.getElementById("mon-snap-selected").onclick = async () => {
            const id = document.getElementById("mon-pack-filter").value || "ALL";
            await Api.captureSnapshot(id);
            UI.toast(`Snapshot captured for ${id}`, "info");
            this.render(container);
        };

        document.getElementById("mon-snap-all").onclick = async () => {
            await Api.captureSnapshot("ALL");
            UI.toast("Captured fleet-wide monitoring snapshot", "info");
            this.render(container);
        };
    }
};

const AnalyticsView = {
    async render(container) {
        const [analysisRes, batRes] = await Promise.all([Api.getAnalysis(), Api.getBatteries()]);
        const items = analysisRes.analyses || [];
        const batteries = batRes.batteries || [];

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Fleet Analytics &amp; Health Analysis</h1>
                    <p>Rule-based C++17 diagnostics, thermal trends, and per-pack recommendations</p>
                </div>
            </div>

            <div class="banner">
                <strong>Educational Diagnostics Notice:</strong> Health scores, condition grades, and recommendations are computed by C++17 rule-based formulas and configurable thresholds (not laboratory-grade BMS diagnostics).
            </div>

            <section class="grid-2">
                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Pack Temperature Profile (°C)</h3>
                        <span class="badge neutral">${batteries.length} Packs</span>
                    </div>
                    <div class="chart-box" style="height:220px;"><canvas id="chart-analytics-temp"></canvas></div>
                </div>
                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Composite Health Score (0–100)</h3>
                        <span class="badge neutral">C++ Weighted Score</span>
                    </div>
                    <div class="chart-box" style="height:220px;"><canvas id="chart-analytics-score"></canvas></div>
                </div>
            </section>

            <div class="grid-2">
                ${items.map(a => `
                    <div class="card">
                        <div class="card-header">
                            <div>
                                <h3 class="card-title">${UI.esc(a.batteryId)} — ${UI.esc(a.batteryName)}</h3>
                                <p class="card-subtitle">${UI.esc(a.architecture)} · Condition: <strong>${UI.esc(a.condition)}</strong></p>
                            </div>
                            ${UI.badge(a.classification)}
                        </div>

                        <div class="grid-2" style="gap:10px; margin-bottom:14px;">
                            <div>
                                <div style="font-size:11px; color:var(--text-secondary); margin-bottom:4px; font-weight:600;">STATE OF HEALTH (SOH)</div>
                                ${UI.metricBar(a.soh, "soh")}
                            </div>
                            <div>
                                <div style="font-size:11px; color:var(--text-secondary); margin-bottom:4px; font-weight:600;">STATE OF CHARGE (SOC)</div>
                                ${UI.metricBar(a.soc, "soc")}
                            </div>
                        </div>

                        <div style="display:flex; gap:18px; flex-wrap:wrap; font-size:12px; color:var(--text-secondary); margin-bottom:12px;">
                            <span>Composite Score: <strong style="color:var(--accent-teal);">${Number(a.compositeScore).toFixed(1)}/100</strong></span>
                            <span>Volt Deviation: <strong>${Number(a.voltageDeviationPct).toFixed(2)}%</strong></span>
                            <span>Cycle Stress: <strong>${Number(a.cycleStressFactor).toFixed(3)}</strong></span>
                        </div>

                        <div style="border-top:1px solid var(--border-color); padding-top:10px;">
                            <div style="font-size:11px; text-transform:uppercase; color:var(--text-secondary); margin-bottom:6px; font-weight:600;">Recommendations</div>
                            <ul style="margin:0; padding-left:18px; font-size:13px; color:var(--text-main); display:grid; gap:4px;">
                                ${a.recommendations.map(rec => `<li>${UI.esc(rec)}</li>`).join("")}
                            </ul>
                        </div>
                    </div>
                `).join("")}
            </div>
        `;

        this.drawSimpleBars("chart-analytics-temp", batteries.map(b => ({ label: b.id.replace("EV-", ""), val: Number(b.temperature), max: 60 })), "#E28A00");
        this.drawSimpleBars("chart-analytics-score", items.map(a => ({ label: a.batteryId.replace("EV-", ""), val: Number(a.compositeScore), max: 100 })), "#087F73");
    },

    drawSimpleBars(canvasId, series, color) {
        const canvas = document.getElementById(canvasId);
        if (!canvas || series.length === 0) return;
        const rect = canvas.parentElement.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;
        canvas.width = rect.width * dpr;
        canvas.height = rect.height * dpr;
        const ctx = canvas.getContext("2d");
        ctx.scale(dpr, dpr);

        const w = rect.width;
        const h = rect.height;
        const pad = { top: 18, right: 16, bottom: 30, left: 36 };
        const plotW = w - pad.left - pad.right;
        const plotH = h - pad.top - pad.bottom;

        ctx.clearRect(0, 0, w, h);
        const maxVal = series[0].max || 100;

        for (let i = 0; i <= 4; i++) {
            const y = pad.top + (plotH * i) / 4;
            ctx.strokeStyle = "#ECEFF3";
            ctx.beginPath();
            ctx.moveTo(pad.left, y);
            ctx.lineTo(w - pad.right, y);
            ctx.stroke();

            ctx.fillStyle = "#7B858D";
            ctx.font = "11px Inter, sans-serif";
            ctx.textAlign = "right";
            ctx.fillText(String(Math.round(maxVal * (1 - i / 4))), pad.left - 6, y + 4);
        }

        const slice = series.slice(0, 8);
        const slotW = plotW / slice.length;
        const barW = Math.max(12, Math.min(28, slotW * 0.48));

        slice.forEach((pt, idx) => {
            const x = pad.left + slotW * idx + (slotW - barW) / 2;
            const bh = (Math.max(0, Math.min(maxVal, pt.val)) / maxVal) * plotH;
            ctx.fillStyle = color;
            ctx.fillRect(x, pad.top + plotH - bh, barW, bh);

            ctx.fillStyle = "#7B858D";
            ctx.textAlign = "center";
            ctx.fillText(pt.label, x + barW / 2, h - 10);
        });
    }
};
