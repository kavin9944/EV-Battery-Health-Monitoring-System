/* Dashboard Overview Module (Matches Reference Layout & Light Engineering Theme) */
const DashboardView = {
    async render(container) {
        const data = await Api.getDashboard();
        const s = data.summary || {};
        const batteries = data.batteries || [];
        const alerts = data.recentAlerts || [];
        const readings = data.recentReadings || [];

        const totalCapacityKwh = batteries.reduce((acc, b) => acc + Number(b.capacity || 0), 0);

        container.innerHTML = `
            <!-- 1. Top 5 KPI Cards -->
            <section class="kpi-grid-5">
                <div class="kpi-card">
                    <span class="kpi-label">Registered Batteries</span>
                    <span class="kpi-value teal">${s.totalBatteries ?? 0}</span>
                    <span class="kpi-sub">${totalCapacityKwh.toFixed(1)} kWh total capacity</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Average SOH</span>
                    <span class="kpi-value healthy">${Number(s.avgSOH || 0).toFixed(1)}%</span>
                    <span class="kpi-sub">Fleet health retention</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Average SOC</span>
                    <span class="kpi-value">${Number(s.avgSOC || 0).toFixed(1)}%</span>
                    <span class="kpi-sub">Mean charge state</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Average Temperature</span>
                    <span class="kpi-value ${Number(s.avgTemperature) > 40 ? "warning" : ""}">${Number(s.avgTemperature || 0).toFixed(1)} °C</span>
                    <span class="kpi-sub">Mean pack temp</span>
                </div>
                <div class="kpi-card">
                    <span class="kpi-label">Unread Alerts</span>
                    <span class="kpi-value ${Number(s.activeAlerts) > 0 ? "critical" : "healthy"}">${s.activeAlerts ?? 0}</span>
                    <span class="kpi-sub">Active notifications</span>
                </div>
            </section>

            <!-- 2. Battery Condition Summary (3 Horizontal Status Cards) -->
            <section class="condition-grid">
                <div class="condition-card">
                    <span class="condition-title">Healthy Packs</span>
                    <span class="condition-pill healthy">${s.healthyCount ?? 0} Healthy</span>
                </div>
                <div class="condition-card">
                    <span class="condition-title">Warning Packs</span>
                    <span class="condition-pill warning">${s.warningCount ?? 0} Warning</span>
                </div>
                <div class="condition-card">
                    <span class="condition-title">Critical Packs</span>
                    <span class="condition-pill critical">${s.criticalCount ?? 0} Critical</span>
                </div>
            </section>

            <!-- 3. Charts & Analytics (Grouped Bar Chart + Doughnut Chart) -->
            <section class="grid-2">
                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Battery Health &amp; Charge Overview</h3>
                        <button class="btn small" onclick="App.navigate('analytics')">Open Analytics</button>
                    </div>
                    <div class="chart-box"><canvas id="chart-soh-soc"></canvas></div>
                </div>

                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Fleet Condition Summary</h3>
                        <button class="btn small" onclick="App.navigate('batteries')">Manage Batteries</button>
                    </div>
                    <div class="chart-box"><canvas id="chart-condition-doughnut"></canvas></div>
                </div>
            </section>

            <!-- 4. Lower Dashboard Sections (Recent Alerts + Recent Monitoring Activity) -->
            <section class="grid-2">
                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Recent Alerts</h3>
                        <button class="btn small" onclick="App.navigate('alerts')">All Alerts</button>
                    </div>
                    ${alerts.length === 0 ? `<p class="card-subtitle">No alerts recorded.</p>` : `
                        <div class="table-wrap">
                            <table>
                                <thead>
                                    <tr>
                                        <th>Battery ID</th>
                                        <th>Alert</th>
                                        <th>Severity</th>
                                        <th>Date</th>
                                    </tr>
                                </thead>
                                <tbody>
                                    ${alerts.slice(0, 5).map(a => `
                                        <tr>
                                            <td><code>${UI.esc(a.batteryId)}</code></td>
                                            <td style="white-space:normal; min-width:170px;">${UI.esc(a.message)}</td>
                                            <td>${UI.badge(a.severity)}</td>
                                            <td style="color:var(--text-secondary);">${UI.esc(String(a.timestamp || "").split(" ")[0])}</td>
                                        </tr>
                                    `).join("")}
                                </tbody>
                            </table>
                        </div>
                    `}
                </div>

                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Recent Monitoring Activity</h3>
                        <button class="btn small" onclick="App.navigate('monitoring')">Live Monitor</button>
                    </div>
                    ${readings.length === 0 ? `<p class="card-subtitle">No monitoring activity recorded.</p>` : `
                        <div class="table-wrap">
                            <table>
                                <thead>
                                    <tr>
                                        <th>Battery ID</th>
                                        <th class="num">Voltage</th>
                                        <th class="num">Temp</th>
                                        <th class="num">SOC</th>
                                        <th class="num">SOH</th>
                                    </tr>
                                </thead>
                                <tbody>
                                    ${readings.slice(0, 5).map(r => `
                                        <tr>
                                            <td><code>${UI.esc(r.batteryId)}</code></td>
                                            <td class="num">${Number(r.voltage).toFixed(1)} V</td>
                                            <td class="num">${Number(r.temperature).toFixed(1)} °C</td>
                                            <td class="num">${Number(r.soc).toFixed(1)}%</td>
                                            <td class="num">${Number(r.soh).toFixed(1)}%</td>
                                        </tr>
                                    `).join("")}
                                </tbody>
                            </table>
                        </div>
                    `}
                </div>
            </section>
        `;

        this.drawGroupedBarChart("chart-soh-soc", batteries);
        this.drawDoughnutChart("chart-condition-doughnut", s.healthyCount || 0, s.warningCount || 0, s.criticalCount || 0);
    },

    drawGroupedBarChart(canvasId, items) {
        const canvas = document.getElementById(canvasId);
        if (!canvas || items.length === 0) return;

        const rect = canvas.parentElement.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;
        canvas.width = rect.width * dpr;
        canvas.height = rect.height * dpr;
        const ctx = canvas.getContext("2d");
        ctx.scale(dpr, dpr);

        const w = rect.width;
        const h = rect.height;
        const pad = { top: 34, right: 16, bottom: 32, left: 36 };
        const plotW = w - pad.left - pad.right;
        const plotH = h - pad.top - pad.bottom;

        ctx.clearRect(0, 0, w, h);

        // Top-center legend matching reference
        ctx.font = "12px Inter, Segoe UI, sans-serif";
        const legX = w / 2 - 75;
        ctx.fillStyle = "#087F73";
        ctx.fillRect(legX, 6, 22, 10);
        ctx.fillStyle = "#7B858D";
        ctx.textAlign = "left";
        ctx.fillText("SOH (%)", legX + 28, 15);

        ctx.fillStyle = "#4285E8";
        ctx.fillRect(legX + 92, 6, 22, 10);
        ctx.fillStyle = "#7B858D";
        ctx.fillText("SOC (%)", legX + 120, 15);

        // Y-axis grid lines (0..100 step 10)
        ctx.lineWidth = 1;
        ctx.font = "11px Inter, Segoe UI, sans-serif";
        for (let val = 0; val <= 100; val += 10) {
            const y = pad.top + plotH - (val / 100) * plotH;
            ctx.strokeStyle = "#ECEFF3";
            ctx.beginPath();
            ctx.moveTo(pad.left, y);
            ctx.lineTo(w - pad.right, y);
            ctx.stroke();

            if (val % 20 === 0 || val === 100 || val === 10 || val === 30 || val === 50 || val === 70 || val === 90) {
                ctx.fillStyle = "#7B858D";
                ctx.textAlign = "right";
                ctx.fillText(String(val), pad.left - 6, y + 4);
            }
        }

        const slice = items.slice(0, 8);
        const groupW = plotW / slice.length;
        const barW = Math.max(8, Math.min(20, groupW * 0.30));

        const drawRoundedTopBar = (x, y, bw, bh, color) => {
            if (bh <= 0) return;
            const r = Math.min(4, bw / 2, bh);
            ctx.fillStyle = color;
            ctx.beginPath();
            ctx.moveTo(x, y + bh);
            ctx.lineTo(x, y + r);
            ctx.quadraticCurveTo(x, y, x + r, y);
            ctx.lineTo(x + bw - r, y);
            ctx.quadraticCurveTo(x + bw, y, x + bw, y + r);
            ctx.lineTo(x + bw, y + bh);
            ctx.closePath();
            ctx.fill();
        };

        slice.forEach((b, idx) => {
            const cx = pad.left + groupW * idx + groupW / 2;
            const sohH = (Math.max(0, Math.min(100, Number(b.soh))) / 100) * plotH;
            const socH = (Math.max(0, Math.min(100, Number(b.soc))) / 100) * plotH;

            drawRoundedTopBar(cx - barW - 2, pad.top + plotH - sohH, barW, sohH, "#087F73");
            drawRoundedTopBar(cx + 2, pad.top + plotH - socH, barW, socH, "#4285E8");

            ctx.fillStyle = "#7B858D";
            ctx.textAlign = "center";
            ctx.font = "11px Inter, Segoe UI, sans-serif";
            ctx.fillText(b.id.replace("EV-", ""), cx, h - 10);
        });
    },

    drawDoughnutChart(canvasId, healthy, warning, critical) {
        const canvas = document.getElementById(canvasId);
        if (!canvas) return;

        const rect = canvas.parentElement.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;
        canvas.width = rect.width * dpr;
        canvas.height = rect.height * dpr;
        const ctx = canvas.getContext("2d");
        ctx.scale(dpr, dpr);

        const w = rect.width;
        const h = rect.height;
        ctx.clearRect(0, 0, w, h);

        const total = healthy + warning + critical;
        const cx = w / 2;
        const cy = (h - 32) / 2;
        const outerR = Math.min(w, h - 42) * 0.42;
        const innerR = outerR * 0.52;

        const segments = [
            { label: "Healthy", value: healthy, color: "#07845B" },
            { label: "Warning", value: warning, color: "#E28A00" },
            { label: "Critical", value: critical, color: "#C52D27" }
        ];

        if (total === 0) {
            ctx.beginPath();
            ctx.arc(cx, cy, outerR, 0, Math.PI * 2);
            ctx.arc(cx, cy, innerR, 0, Math.PI * 2, true);
            ctx.fillStyle = "#E2E6EC";
            ctx.fill();
        } else {
            let startAngle = -Math.PI / 2;
            segments.forEach(seg => {
                if (seg.value <= 0) return;
                const sliceAngle = (seg.value / total) * Math.PI * 2;
                ctx.beginPath();
                ctx.arc(cx, cy, outerR, startAngle, startAngle + sliceAngle);
                ctx.arc(cx, cy, innerR, startAngle + sliceAngle, startAngle, true);
                ctx.closePath();
                ctx.fillStyle = seg.color;
                ctx.fill();
                ctx.strokeStyle = "#FFFFFF";
                ctx.lineWidth = 2;
                ctx.stroke();
                startAngle += sliceAngle;
            });
        }

        // Bottom legend matching reference
        ctx.font = "12px Inter, Segoe UI, sans-serif";
        const legStart = w / 2 - 115;
        const legY = h - 14;
        segments.forEach((seg, i) => {
            const x = legStart + i * 82;
            ctx.fillStyle = seg.color;
            ctx.fillRect(x, legY - 9, 20, 10);
            ctx.fillStyle = "#7B858D";
            ctx.textAlign = "left";
            ctx.fillText(seg.label, x + 25, legY);
        });
    }
};
