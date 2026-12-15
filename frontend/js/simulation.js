/* Battery Charge / Discharge Simulation Module */
const SimulationView = {
    async render(container) {
        const [batRes, simRes] = await Promise.all([Api.getBatteries(), Api.getSimulationHistory()]);
        const batteries = batRes.batteries || [];
        const history = simRes.history || [];

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Charge &amp; Discharge Simulation</h1>
                    <p>Run multi-cycle battery simulations in C++17 and log results to CSV</p>
                </div>
            </div>

            <div class="banner sim">
                <strong>SIMULATED DATA:</strong> Charge and discharge cycles below are mathematical simulations executed by the C++17 backend, not live hardware sensor readings.
            </div>

            <div class="grid-2">
                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Simulation Parameters</h3>
                        <span class="badge warning">Simulated Mode</span>
                    </div>
                    <form id="sim-form" class="form-grid">
                        <label class="field">Target Battery Pack
                            <select name="batteryId" id="sim-battery-select" required>
                                ${batteries.map(b => `<option value="${UI.esc(b.id)}" data-soc="${b.soc}">${UI.esc(b.id)} — ${UI.esc(b.name)} (SOC ${Number(b.soc).toFixed(0)}%)</option>`).join("")}
                            </select>
                        </label>
                        <label class="field">Operation Mode
                            <select name="mode">
                                <option value="Charge">Charge Cycle (+6.5% SOC/cycle)</option>
                                <option value="Discharge">Discharge Cycle (-5.5% SOC/cycle)</option>
                            </select>
                        </label>
                        <label class="field">Starting SOC (%)
                            <input name="startSoc" id="sim-start-soc" type="number" min="0" max="100" step="0.5" value="${batteries[0]?.soc ?? 50}" required>
                        </label>
                        <label class="field">Cycles (1 - 50)
                            <input name="cycles" type="number" min="1" max="50" value="6" required>
                        </label>
                    </form>
                    <div style="margin-top:14px; display:flex; align-items:center; justify-content:space-between; gap:12px; flex-wrap:wrap;">
                        <label style="display:flex; align-items:center; gap:8px; font-size:13px; color:var(--text-muted); cursor:pointer;">
                            <input type="checkbox" id="sim-apply-cb" checked> Apply updated state to battery &amp; save CSV
                        </label>
                        <button class="btn primary" id="sim-run-btn">⚡ Run C++ Simulation</button>
                    </div>
                </div>

                <div class="card">
                    <div class="card-header">
                        <h3 class="card-title">Simulated Pack State</h3>
                        <span id="sim-status-badge" class="badge neutral">Ready</span>
                    </div>
                    <div class="battery-pack-visual" style="margin-bottom:14px;">
                        <div class="pack-shell">
                            <div class="pack-fill" id="sim-pack-fill" style="width:${batteries[0]?.soc ?? 50}%;"></div>
                        </div>
                        <div class="pack-terminal"></div>
                        <div style="min-width:74px; text-align:right;">
                            <div style="font-size:20px; font-weight:700;" id="sim-soc-readout">${Number(batteries[0]?.soc ?? 50).toFixed(1)}%</div>
                            <div style="font-size:11px; color:var(--text-muted);">Simulated SOC</div>
                        </div>
                    </div>
                    <div class="chart-box" style="height:165px;"><canvas id="sim-chart"></canvas></div>
                </div>
            </div>

            <div class="card" id="sim-steps-card" style="display:none;">
                <div class="card-header">
                    <h3 class="card-title">Cycle-by-Cycle Simulation Output</h3>
                    <span class="badge warning" id="sim-label-badge">SIMULATED DATA</span>
                </div>
                <div class="table-wrap" id="sim-steps-table"></div>
            </div>

            <div class="card">
                <div class="card-header">
                    <h3 class="card-title">Saved Simulation History</h3>
                    <span class="card-subtitle">${history.length} runs logged in simulation_history.csv</span>
                </div>
                <div class="table-wrap">
                    <table>
                        <thead>
                            <tr>
                                <th>Sim ID</th>
                                <th>Battery</th>
                                <th>Mode</th>
                                <th class="num">Cycles</th>
                                <th class="num">Start SOC</th>
                                <th class="num">End SOC</th>
                                <th class="num">End Volt</th>
                                <th class="num">End Temp</th>
                                <th>Status</th>
                                <th>Timestamp</th>
                            </tr>
                        </thead>
                        <tbody>
                            ${history.length === 0 ? `<tr><td colspan="10" style="text-align:center; color:var(--text-muted);">No simulations recorded yet.</td></tr>` :
                            history.map(h => `
                                <tr>
                                    <td><code>${UI.esc(h.simId)}</code></td>
                                    <td><strong>${UI.esc(h.batteryId)}</strong></td>
                                    <td>${UI.esc(h.mode)}</td>
                                    <td class="num">${h.cycles}</td>
                                    <td class="num">${Number(h.startSoc).toFixed(1)}%</td>
                                    <td class="num">${Number(h.endSoc).toFixed(1)}%</td>
                                    <td class="num">${Number(h.endVoltage).toFixed(1)} V</td>
                                    <td class="num">${Number(h.endTemp).toFixed(1)} °C</td>
                                    <td>${UI.badge(h.status)}</td>
                                    <td style="color:var(--text-muted);">${UI.esc(h.timestamp)}</td>
                                </tr>
                            `).join("")}
                        </tbody>
                    </table>
                </div>
            </div>
        `;

        const select = document.getElementById("sim-battery-select");
        select.onchange = () => {
            const opt = select.selectedOptions[0];
            if (opt) {
                const soc = Number(opt.dataset.soc || 50);
                document.getElementById("sim-start-soc").value = soc;
                this.updateGauge(soc);
            }
        };

        document.getElementById("sim-run-btn").onclick = async () => {
            const form = document.getElementById("sim-form");
            if (!form.reportValidity()) return;
            const fd = new FormData(form);
            const payload = {
                batteryId: fd.get("batteryId"),
                mode: fd.get("mode"),
                startSoc: Number(fd.get("startSoc")),
                cycles: Number(fd.get("cycles")),
                apply: document.getElementById("sim-apply-cb").checked ? "true" : "false"
            };
            try {
                const res = await Api.runSimulation(payload);
                UI.toast(`Simulation ${res.record.simId} completed`, "info");
                this.updateGauge(res.record.endSoc);
                document.getElementById("sim-status-badge").outerHTML = UI.badge(res.record.status).replace("<span ", '<span id="sim-status-badge" ');
                this.drawSimChart(res.steps || []);
                this.renderStepsTable(res.steps || []);
                App.refreshBadges();
            } catch (err) {
                UI.toast(err.message, "error");
            }
        };
    },

    updateGauge(soc) {
        const clamped = Math.max(0, Math.min(100, Number(soc) || 0));
        const fill = document.getElementById("sim-pack-fill");
        const txt = document.getElementById("sim-soc-readout");
        if (fill) {
            fill.style.width = `${clamped.toFixed(1)}%`;
            fill.style.background = clamped < 20 ? "var(--status-critical)" : clamped < 30 ? "var(--status-warning)" : "var(--accent-teal)";
        }
        if (txt) txt.textContent = `${clamped.toFixed(1)}%`;
    },

    renderStepsTable(steps) {
        const card = document.getElementById("sim-steps-card");
        const wrap = document.getElementById("sim-steps-table");
        card.style.display = "block";
        wrap.innerHTML = `
            <table>
                <thead>
                    <tr>
                        <th class="num">Cycle</th>
                        <th class="num">Sim SOC</th>
                        <th class="num">Sim Voltage</th>
                        <th class="num">Sim Temp</th>
                        <th class="num">Sim SOH</th>
                        <th>Status</th>
                    </tr>
                </thead>
                <tbody>
                    ${steps.map(st => `
                        <tr>
                            <td class="num">#${st.cycle}</td>
                            <td class="num">${Number(st.soc).toFixed(1)}%</td>
                            <td class="num">${Number(st.voltage).toFixed(1)} V</td>
                            <td class="num">${Number(st.temperature).toFixed(1)} °C</td>
                            <td class="num">${Number(st.soh).toFixed(2)}%</td>
                            <td>${UI.badge(st.status)}</td>
                        </tr>
                    `).join("")}
                </tbody>
            </table>
        `;
    },

    drawSimChart(steps) {
        const canvas = document.getElementById("sim-chart");
        if (!canvas || steps.length === 0) return;
        const rect = canvas.parentElement.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;
        canvas.width = rect.width * dpr;
        canvas.height = rect.height * dpr;
        const ctx = canvas.getContext("2d");
        ctx.scale(dpr, dpr);

        const w = rect.width;
        const h = rect.height;
        const pad = { top: 18, right: 16, bottom: 26, left: 36 };
        const plotW = w - pad.left - pad.right;
        const plotH = h - pad.top - pad.bottom;

        ctx.clearRect(0, 0, w, h);
        ctx.strokeStyle = "#ECEFF3";
        ctx.lineWidth = 1;
        for (let i = 0; i <= 2; i++) {
            const y = pad.top + (plotH * i) / 2;
            ctx.beginPath();
            ctx.moveTo(pad.left, y);
            ctx.lineTo(w - pad.right, y);
            ctx.stroke();
            ctx.fillStyle = "#7B858D";
            ctx.font = "11px Inter, sans-serif";
            ctx.fillText(`${100 - i * 50}%`, 4, y + 4);
        }

        ctx.strokeStyle = "#087F73";
        ctx.lineWidth = 2.5;
        ctx.beginPath();
        steps.forEach((st, idx) => {
            const x = pad.left + (steps.length === 1 ? plotW / 2 : (plotW * idx) / (steps.length - 1));
            const y = pad.top + plotH - (Math.max(0, Math.min(100, st.soc)) / 100) * plotH;
            if (idx === 0) ctx.moveTo(x, y);
            else ctx.lineTo(x, y);
        });
        ctx.stroke();
    }
};
