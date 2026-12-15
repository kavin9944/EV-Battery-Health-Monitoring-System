/* Main Application Router & Shell Controller */
const App = {
    currentPage: "dashboard",
    pages: {
        dashboard:  { title: "Dashboard",   view: DashboardView },
        batteries:  { title: "Batteries",   view: BatteriesView },
        monitoring: { title: "Monitoring",  view: MonitoringView },
        simulation: { title: "Simulation",  view: SimulationView },
        alerts:     { title: "Alerts",      view: AlertsView },
        analytics:  { title: "Analytics",   view: AnalyticsView },
        data:       { title: "Data",        view: DataView },
        reports:    { title: "Reports",     view: ReportsView },
        settings:   { title: "Settings",    view: SettingsView }
    },

    init() {
        document.querySelectorAll("#sidebar-nav .nav-item").forEach(btn => {
            btn.onclick = () => {
                this.navigate(btn.dataset.page);
                document.getElementById("sidebar").classList.remove("open");
            };
        });

        document.getElementById("sidebar-toggle").onclick = () => {
            document.getElementById("sidebar").classList.add("open");
        };
        document.getElementById("sidebar-close").onclick = () => {
            document.getElementById("sidebar").classList.remove("open");
        };

        document.getElementById("open-settings-btn").onclick = () => {
            this.navigate("settings");
            document.getElementById("sidebar").classList.remove("open");
        };

        document.getElementById("signout-btn").onclick = () => {
            UI.toast("Session locked: Fleet Administrator", "info");
        };

        this.refreshBadges();
        this.navigate("dashboard");
    },

    async refreshBadges() {
        try {
            const health = await Api.getHealth();
            const meta = document.getElementById("engine-meta");
            if (meta) {
                meta.textContent = `ADMIN · ${health.totalBatteries} Packs`;
            }

            const badge = document.getElementById("nav-alert-badge");
            if (badge) {
                if (health.activeAlerts > 0) {
                    badge.textContent = health.activeAlerts;
                    badge.classList.remove("hidden");
                } else {
                    badge.classList.add("hidden");
                }
            }
        } catch (err) {
            const meta = document.getElementById("engine-meta");
            if (meta) meta.textContent = "ADMIN · Offline";
        }
    },

    async navigate(pageKey, searchArg = "") {
        const route = this.pages[pageKey] || this.pages.dashboard;
        this.currentPage = pageKey;

        document.querySelectorAll("#sidebar-nav .nav-item").forEach(btn => {
            btn.classList.toggle("active", btn.dataset.page === pageKey);
        });

        const mobileTitle = document.getElementById("mobile-page-title");
        if (mobileTitle) mobileTitle.textContent = route.title;

        const container = document.getElementById("app-content");
        container.innerHTML = `<div class="loading-box">Loading ${UI.esc(route.title)}...</div>`;

        try {
            await route.view.render(container, searchArg);
        } catch (err) {
            container.innerHTML = `
                <div class="card" style="border-color:var(--status-critical);">
                    <h3 class="card-title" style="color:var(--status-critical);">Backend Communication Error</h3>
                    <p style="margin-top:8px; color:var(--text-secondary);">${UI.esc(err.message)}</p>
                </div>
            `;
        }
    }
};

document.addEventListener("DOMContentLoaded", () => App.init());
