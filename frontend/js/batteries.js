/* Battery Management (CRUD, Search, Filter, Sort, Undo) */
const BatteriesView = {
    state: { q: "", status: "All", sort: "" },

    async render(container, initialSearch = "") {
        if (initialSearch) this.state.q = initialSearch;

        container.innerHTML = `
            <div class="page-head">
                <div>
                    <h1>Battery Inventory</h1>
                    <p>Manage registered EV battery packs, telemetry, and CSV records</p>
                </div>
            </div>

            <div class="card">
                <div class="toolbar">
                    <input type="search" id="bat-search" placeholder="Search ID, name, chemistry..." value="${UI.esc(this.state.q)}" style="min-width:210px;">
                    <select id="bat-status">
                        <option value="All">All Statuses</option>
                        <option value="Healthy">Healthy</option>
                        <option value="Warning">Warning</option>
                        <option value="Critical">Critical</option>
                    </select>
                    <select id="bat-sort">
                        <option value="">Default Order</option>
                        <option value="soh_desc">Sort: SOH High → Low</option>
                        <option value="soh_asc">Sort: SOH Low → High</option>
                        <option value="voltage_desc">Sort: Voltage High → Low</option>
                        <option value="soc_asc">Sort: SOC Low → High</option>
                    </select>
                    <div class="spacer"></div>
                    <button class="btn" id="bat-undo-btn">↶ Undo Delete</button>
                    <button class="btn primary" id="bat-add-btn">+ Add Battery</button>
                </div>
            </div>

            <div class="table-wrap" id="bat-table-wrap">
                <div class="content-area">Loading battery inventory...</div>
            </div>
        `;

        document.getElementById("bat-status").value = this.state.status;
        document.getElementById("bat-sort").value = this.state.sort;

        document.getElementById("bat-search").oninput = (e) => {
            this.state.q = e.target.value.trim();
            this.loadTable();
        };
        document.getElementById("bat-status").onchange = (e) => {
            this.state.status = e.target.value;
            this.loadTable();
        };
        document.getElementById("bat-sort").onchange = (e) => {
            this.state.sort = e.target.value;
            this.loadTable();
        };
        document.getElementById("bat-add-btn").onclick = () => this.openBatteryModal(null);
        document.getElementById("bat-undo-btn").onclick = async () => {
            try {
                await Api.undoDelete();
                UI.toast("Restored last deleted battery", "info");
                this.loadTable();
                App.refreshBadges();
            } catch (err) {
                UI.toast(err.message, "warn");
            }
        };

        await this.loadTable();
    },

    async loadTable() {
        const wrap = document.getElementById("bat-table-wrap");
        const res = await Api.getBatteries(this.state);
        const list = res.batteries || [];

        if (list.length === 0) {
            wrap.innerHTML = `<div style="padding:28px; text-align:center; color:var(--text-secondary);">No matching battery packs found.</div>`;
            return;
        }

        wrap.innerHTML = `
            <table>
                <thead>
                    <tr>
                        <th>Battery ID</th>
                        <th>Pack Name</th>
                        <th>Chem</th>
                        <th class="num">Voltage</th>
                        <th class="num">Temp</th>
                        <th class="num">Capacity</th>
                        <th>SOC</th>
                        <th>SOH</th>
                        <th>Status</th>
                        <th>Actions</th>
                    </tr>
                </thead>
                <tbody>
                    ${list.map(b => `
                        <tr>
                            <td><code>${UI.esc(b.id)}</code></td>
                            <td>
                                <strong>${UI.esc(b.name)}</strong>
                                <div style="font-size:11px; color:var(--text-secondary);">${UI.esc(b.architecture)} · ${b.cycleCount} cycles</div>
                            </td>
                            <td><span class="badge neutral">${UI.esc(b.chemistry)}</span></td>
                            <td class="num">${Number(b.voltage).toFixed(1)} / ${Number(b.nominalVoltage).toFixed(0)} V</td>
                            <td class="num">${Number(b.temperature).toFixed(1)} °C</td>
                            <td class="num">${Number(b.capacity).toFixed(1)} / ${Number(b.nominalCapacity).toFixed(1)} kWh</td>
                            <td style="min-width:135px;">${UI.metricBar(b.soc, "soc")}</td>
                            <td style="min-width:135px;">${UI.metricBar(b.soh, "soh")}</td>
                            <td>${UI.badge(b.status)}</td>
                            <td>
                                <div style="display:flex; gap:6px;">
                                    <button class="btn small" data-edit="${UI.esc(b.id)}">Edit</button>
                                    <button class="btn small danger" data-del="${UI.esc(b.id)}">Delete</button>
                                </div>
                            </td>
                        </tr>
                    `).join("")}
                </tbody>
            </table>
        `;

        wrap.querySelectorAll("[data-edit]").forEach(btn => {
            btn.onclick = () => {
                const bat = list.find(x => x.id === btn.dataset.edit);
                if (bat) this.openBatteryModal(bat);
            };
        });

        wrap.querySelectorAll("[data-del]").forEach(btn => {
            btn.onclick = async () => {
                const id = btn.dataset.del;
                if (!confirm(`Delete battery ${id}?`)) return;
                try {
                    await Api.deleteBattery(id);
                    UI.toast(`Deleted ${id} (Undo available)`, "info");
                    this.loadTable();
                    App.refreshBadges();
                } catch (err) {
                    UI.toast(err.message, "error");
                }
            };
        });
    },

    openBatteryModal(battery) {
        const isEdit = !!battery;
        const body = `
            <form id="bat-form" class="form-grid">
                <label class="field">Battery ID
                    <input name="id" required ${isEdit ? "readonly" : ""} value="${UI.esc(battery?.id || "EV-BAT-")}" placeholder="EV-BAT-109">
                </label>
                <label class="field">Pack Name
                    <input name="name" required value="${UI.esc(battery?.name || "")}" placeholder="Model Y Long Range">
                </label>
                <label class="field">Chemistry
                    <select name="chemistry">
                        <option value="NMC" ${battery?.chemistry === "NMC" ? "selected" : ""}>NMC</option>
                        <option value="NCA" ${battery?.chemistry === "NCA" ? "selected" : ""}>NCA</option>
                        <option value="LFP" ${battery?.chemistry === "LFP" ? "selected" : ""}>LFP</option>
                    </select>
                </label>
                <label class="field">Nominal Voltage (V)
                    <input name="nominalVoltage" type="number" step="0.1" required ${isEdit ? "readonly" : ""} value="${battery?.nominalVoltage ?? 400}">
                </label>
                <label class="field">Measured Voltage (V)
                    <input name="voltage" type="number" step="0.1" required value="${battery?.voltage ?? 392}">
                </label>
                <label class="field">Temperature (°C)
                    <input name="temperature" type="number" step="0.1" required value="${battery?.temperature ?? 28}">
                </label>
                <label class="field">Nominal Capacity (kWh)
                    <input name="nominalCapacity" type="number" step="0.1" required ${isEdit ? "readonly" : ""} value="${battery?.nominalCapacity ?? 75}">
                </label>
                <label class="field">Current Capacity (kWh)
                    <input name="capacity" type="number" step="0.1" required value="${battery?.capacity ?? 72}">
                </label>
                <label class="field">Cycle Count
                    <input name="cycleCount" type="number" required value="${battery?.cycleCount ?? 100}">
                </label>
                <label class="field">State of Charge (%)
                    <input name="soc" type="number" step="0.1" min="0" max="100" required value="${battery?.soc ?? 80}">
                </label>
            </form>
        `;
        const footer = `
            <button class="btn" id="modal-cancel">Cancel</button>
            <button class="btn primary" id="modal-save">${isEdit ? "Save Changes" : "Create Pack"}</button>
        `;
        UI.openModal(isEdit ? `Edit ${battery.id}` : "Add EV Battery Pack", body, footer);
        document.getElementById("modal-cancel").onclick = () => UI.closeModal();
        document.getElementById("modal-save").onclick = async () => {
            const form = document.getElementById("bat-form");
            if (!form.reportValidity()) return;
            const fd = new FormData(form);
            const payload = {
                id: fd.get("id").trim(),
                name: fd.get("name").trim(),
                chemistry: fd.get("chemistry"),
                nominalVoltage: Number(fd.get("nominalVoltage")),
                voltage: Number(fd.get("voltage")),
                temperature: Number(fd.get("temperature")),
                nominalCapacity: Number(fd.get("nominalCapacity")),
                capacity: Number(fd.get("capacity")),
                cycleCount: Number(fd.get("cycleCount")),
                soc: Number(fd.get("soc"))
            };
            try {
                if (isEdit) {
                    await Api.updateBattery(battery.id, payload);
                    UI.toast(`Updated ${battery.id}`, "info");
                } else {
                    await Api.addBattery(payload);
                    UI.toast(`Added ${payload.id}`, "info");
                }
                UI.closeModal();
                this.loadTable();
                App.refreshBadges();
            } catch (err) {
                UI.toast(err.message, "error");
            }
        };
    }
};
