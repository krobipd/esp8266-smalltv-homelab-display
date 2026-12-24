function wifiHandler() {
  return {
    ssid: "",
    password: "",
    networks: [],
    scanning: false,
    statusMsg: "",
    showPassword: false,
    connecting: false,

    async scan() {
      this.scanning = true;
      this.statusMsg = "";
      try {
        const res = await apiFetch("/api/v1/wifi/scan");
        const nets = await res.json();
        // process: sort by rssi desc and enrich display fields
        // Bei aktivem Passwortschutz kommt statt der Liste ein 401-Objekt -- kein Array.
        this.networks = (Array.isArray(nets) ? nets : [])
          .map((n) => {
            const rssi =
              typeof n.rssi === "number" ? n.rssi : parseInt(n.rssi) || 0;
            const bars =
              rssi > -50
                ? "▮▮▮▮"
                : rssi > -60
                  ? "▮▮▮▯"
                  : rssi > -70
                    ? "▮▮▯▯"
                    : "▮▯▯▯";
            return {
              ssid: n.ssid || "",
              rssi,
              rssiDisplay: rssi + " dBm",
              bars,
            };
          })
          .sort((a, b) => b.rssi - a.rssi);
      } catch (e) {
        this.statusMsg = T("Search failed");
        this.networks = [];
      }
      this.scanning = false;
    },

    selectNetwork(net) {
      this.ssid = net.ssid;
      // Require the user to provide the password explicitly
      this.password = "";
      this.statusMsg = T("Enter the Wi-Fi password to connect");
      // Eingabefeld fokussieren -- das Passwort wird immer verlangt.
      setTimeout(() => {
        const pw = document.getElementById("password");
        if (pw) pw.focus();
      }, 50);
    },

    async connect() {
      this.statusMsg = T("Connecting…");
      this.connecting = true;
      try {
        const res = await apiFetch("/api/v1/wifi/connect", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ ssid: this.ssid, password: this.password }),
        });
        const j = await res.json();
        if (j.status === "connected") {
          this.statusMsg = T("Connected:") + " " + (j.ip || "");
          this.password = "";
        } else {
          this.statusMsg = T("Error:") + " " + T(j.message || "Connection failed");
        }
      } catch (e) {
        this.statusMsg = T("Device not reachable");
      }
      this.connecting = false;
    },

    async forget() {
      this.ssid = "";
      this.password = "";
      this.statusMsg = T("Fields cleared");
    },

    async init() {
      try {
        const res = await apiFetch("/api/v1/wifi/status");
        const j = await res.json();
        if (j.connected) {
          this.statusMsg = `${T("Connected:")} ${j.ssid} ${j.ip}`;
          this.ssid = j.ssid || this.ssid;
        }
      } catch (e) {
        // ignore
      }
    },
  };
}
