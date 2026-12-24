// SPDX-License-Identifier: GPL-3.0-or-later
//
// Der Kasten "Gerät" auf der Übersicht (index.html): Adresse, WLAN, Firmware, Laufzeit,
// Uhrzeit, Speicher und Belegung — untereinander, nach Themen gruppiert. Alles aus EINEM
// Aufruf (/api/v1/geraet); der ist bewusst getrennt vom Werte-Status, der die
// Datenquellen abruft und auf der Übersicht nichts zu suchen hat.
function geraetHandler() {
  return {
    g: null,
    fehler: "",

    async init() {
      await this.laden();
      // Selten genug, dass eine halbe Minute reicht; die Übersicht ist keine Messseite.
      setInterval(() => {
        if (!document.hidden) this.laden();
      }, 30000);
    },

    async laden() {
      try {
        const r = await apiFetch("/api/v1/geraet");
        if (r.status === 401) {
          // Ohne Anmeldung bleibt der Kasten leer; den Hinweis zeigt der Kopfbereich.
          this.g = null;
          return;
        }
        if (!r.ok) {
          this.fehler = T("Device state not readable");
          return;
        }
        this.g = await r.json();
        this.fehler = "";
      } catch (e) {
        this.fehler = T("Device not reachable");
      }
    },

    // Laufzeit in Worten: Minuten, Stunden, Tage — je nachdem, was gerade aussagt.
    dauerText(sekunden) {
      const s = Number(sekunden) || 0;
      if (s < 3600) return Math.floor(s / 60) + " min";
      if (s < 86400) {
        return Math.floor(s / 3600) + " h " + Math.floor((s % 3600) / 60) + " min";
      }
      const tage = Math.floor(s / 86400);
      return T(tage === 1 ? "# day # h" : "# days # h", tage, Math.floor((s % 86400) / 3600));
    },

    // Das Kürzel der Zeitzone aus der POSIX-Regel: "CET-1CEST,…" → "CET/CEST", deutsch "MEZ/MESZ".
    zonenName() {
      const regel = String((this.g && this.g.zeitzone) || "");
      if (!regel) return "";
      const namen = SPRACHE === "de" ? { CET: "MEZ", CEST: "MESZ" } : {};
      const teile = regel.match(/^([A-Za-z]+)[^A-Za-z]*([A-Za-z]+)?/);
      if (!teile) return regel;
      const eins = namen[teile[1]] || teile[1];
      const zwei = teile[2] ? namen[teile[2]] || teile[2] : "";
      return zwei && zwei !== eins ? eins + "/" + zwei : eins;
    },

    // Die Uhrzeit steht in der Meldung des Geräts und damit in DESSEN Zeitzone. Aus einem
    // Zeitstempel gerechnet stünde hier die Zeit des Betrachters — mit dem Kürzel des
    // Geräts dahinter, also falsch, sobald beide auseinanderliegen.
    uhrText() {
      const g = this.g;
      if (!g) return "";
      const treffer = String(g.zeitStatus || "").match(/(\d{4}-\d{2}-\d{2}) (\d{2}:\d{2})/);
      if (!treffer) return g.zeitOk === false ? T("failed") : "";
      const heute = new Date().toISOString().slice(0, 10);
      const uhr = treffer[1] === heute ? treffer[2] : `${treffer[1]} ${treffer[2]}`;
      return uhr + (g.zeitOk ? "" : ", " + T("failed"));
    },

    // Nach Themen gruppiert, jede Angabe in einer eigenen Zeile. Was das Gerät nicht
    // sagt, bleibt weg — lieber eine Zeile weniger als "unbekannt". Eine Gruppe ohne
    // Zeilen verschwindet mitsamt Überschrift.
    get gruppen() {
      const g = this.g;
      if (!g) return [];
      const kb = (n) => (Number(n) / 1024).toFixed(1).replace(".", SPRACHE === "de" ? "," : ".") + " KB";
      const rohbau = [
        {
          titel: T("Network"),
          zeilen: [
            { name: T("Address"), wert: g.ip },
            { name: T("Wi-Fi"), wert: g.ssid ? g.ssid + (g.rssi ? `, ${g.rssi} dBm` : "") : "" },
          ],
        },
        {
          titel: "Firmware",
          zeilen: [
            { name: "Version", wert: g.version },
            { name: T("Running for"), wert: g.uptimeSec === undefined ? "" : this.dauerText(g.uptimeSec) },
            {
              name: T("Free memory"),
              wert: g.freeHeap === undefined
                ? ""
                : T("# (# % fragmented)", kb(g.freeHeap), Number(g.heapFrag) || 0),
            },
          ],
        },
        {
          titel: T("Time"),
          zeilen: [
            { name: T("Last set"), wert: this.uhrText() },
            { name: T("Time zone"), wert: this.zonenName() },
          ],
        },
        {
          titel: T("Display"),
          zeilen: [
            { name: T("Values"), wert: g.werte === undefined ? "" : T("# of #", g.werte, g.maxWerte) },
            { name: T("Pages in use"), wert: g.seiten === undefined ? "" : T("# of #", g.seiten, g.maxSeiten) },
            { name: T("Rotation"), wert: g.rotation === undefined ? "" : String(g.rotation) },
          ],
        },
      ];
      return rohbau
        .map((gr) => ({ titel: gr.titel, zeilen: gr.zeilen.filter((z) => z.wert !== "" && z.wert !== undefined) }))
        .filter((gr) => gr.zeilen.length > 0);
    },
  };
}
