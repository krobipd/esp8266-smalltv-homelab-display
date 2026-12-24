// SPDX-License-Identifier: GPL-3.0-or-later
//
// Der Kasten "Geraet" auf der UEBERSICHT (index.html), nicht auf der Werte-Seite: Adresse,
// WLAN, Firmware, Laufzeit, Uhrzeit, Speicher, Belegung -- untereinander, nach Themen
// gruppiert. Er zieht alles aus EINEM leichten Aufruf (/api/v1/geraet).
//
// Geprueft wird, was der Kasten aus welchen Daten macht, inklusive der Faelle, in denen
// eine Angabe fehlt: Dann faellt ihre Zeile weg, und eine leere Gruppe verschwindet ganz.
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import vm from "node:vm";

const basis = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const pruefe = (bedingung, text) => {
  if (!bedingung) {
    console.error("FEHLGESCHLAGEN: " + text);
    process.exit(1);
  }
};

const aufbau = (sprache) => {
  const sandbox = {
    console,
    setTimeout,
    setInterval,
    clearInterval,
    TextEncoder,
    Date,
    localStorage: { getItem: () => sprache },
    fetch: async () => ({}),
    apiFetch: async () => ({}),
    document: { addEventListener() {}, getElementById: () => null, hidden: false },
  };
  sandbox.globalThis = sandbox;
  sandbox.window = sandbox;
  vm.createContext(sandbox);
  vm.runInContext(readFileSync(join(basis, "firmware/data/web/js/texte.js"), "utf8"), sandbox);
  vm.runInContext(readFileSync(join(basis, "firmware/data/web/js/utils.js"), "utf8"), sandbox);
  vm.runInContext(readFileSync(join(basis, "firmware/data/web/js/geraetHandler.js"), "utf8"), sandbox);
  return sandbox.geraetHandler();
};

let k = aufbau("en");
const gruppe = (titel) => k.gruppen.find((g) => g.titel === titel);
const feld = (titel, name) => {
  const g = gruppe(titel);
  return g ? (g.zeilen.find((z) => z.name === name) || {}).wert : undefined;
};

// --- Ohne Daten bleibt der Kasten leer ---
pruefe(k.gruppen.length === 0, "leerer Zustand ergibt Gruppen: " + JSON.stringify(k.gruppen));

// --- Vollstaendig ---
const heuteIso = new Date().toISOString().slice(0, 10);
k.g = {
  version: "v0.5.4",
  freeHeap: 15432,
  heapFrag: 14,
  uptimeSec: 627,
  rssi: -58,
  ssid: "Heimnetz",
  ip: "192.0.2.10",
  zeitOk: true,
  zeitStatus: `Synchronized: ${heuteIso} 14:19:09`,
  zeitzone: "CET-1CEST,M3.5.0,M10.5.0/3",
  rotation: 0,
  werte: 2,
  maxWerte: 12,
  seiten: 2,
  maxSeiten: 4,
};

pruefe(k.gruppen.map((g) => g.titel).join(",") === "Network,Firmware,Time,Display",
       "Gruppen oder ihre Reihenfolge falsch: " + k.gruppen.map((g) => g.titel).join(","));
pruefe(feld("Network", "Address") === "192.0.2.10", "Adresse falsch: " + feld("Network", "Address"));
pruefe(feld("Network", "Wi-Fi") === "Heimnetz, -58 dBm", "WLAN falsch: " + feld("Network", "Wi-Fi"));
pruefe(feld("Firmware", "Version") === "v0.5.4", "Version falsch: " + feld("Firmware", "Version"));
pruefe(feld("Firmware", "Running for") === "10 min", "Laufzeit falsch: " + feld("Firmware", "Running for"));
pruefe(feld("Firmware", "Free memory") === "15.1 KB (14 % fragmented)",
       "Speicher falsch: " + feld("Firmware", "Free memory"));
pruefe(feld("Time", "Time zone") === "CET/CEST", "Zone falsch: " + feld("Time", "Time zone"));
pruefe(feld("Display", "Values") === "2 of 12", "Werte falsch: " + feld("Display", "Values"));
pruefe(feld("Display", "Pages in use") === "2 of 4", "Seiten falsch: " + feld("Display", "Pages in use"));
pruefe(feld("Display", "Rotation") === "0", "Drehung falsch: " + feld("Display", "Rotation"));

// --- Die Uhrzeit MUSS die des Geraets sein, nicht die des Browsers. Genau daran ist die
//     erste Fassung in der CI gescheitert (dort laeuft UTC: "12:19 PM"). ---
pruefe(feld("Time", "Last set") === "14:19",
       "Uhrzeit von heute falsch: " + feld("Time", "Last set"));
k.g.zeitStatus = "Synchronized: 2020-01-02 07:05:00";
pruefe(feld("Time", "Last set") === "2020-01-02 07:05",
       "aeltere Zeit ohne Datum: " + feld("Time", "Last set"));

// --- Fehlgeschlagener Abgleich wird benannt, nicht verschwiegen ---
k.g.zeitOk = false;
pruefe(/failed/.test(feld("Time", "Last set")),
       "Fehlschlag wird nicht genannt: " + feld("Time", "Last set"));
k.g.zeitStatus = "no network";
pruefe(feld("Time", "Last set") === "failed",
       "ohne Zeitangabe falsch: " + feld("Time", "Last set"));

// --- Fehlt eine Angabe, faellt genau ihre Zeile weg; eine leere Gruppe verschwindet ---
k.g = { version: "v0.5.4" };
pruefe(k.gruppen.length === 1 && k.gruppen[0].titel === "Firmware",
       "leere Gruppen bleiben stehen: " + JSON.stringify(k.gruppen.map((g) => g.titel)));
pruefe(k.gruppen[0].zeilen.length === 1, "leere Zeilen bleiben stehen");
k.g = { ip: "192.0.2.10", ssid: "" };
pruefe(feld("Network", "Address") === "192.0.2.10" && feld("Network", "Wi-Fi") === undefined,
       "leere SSID ergibt trotzdem eine Zeile");

// --- Laufzeit in allen Stufen ---
pruefe(k.dauerText(400) === "6 min", "Minuten falsch: " + k.dauerText(400));
pruefe(k.dauerText(11520) === "3 h 12 min", "Stunden falsch: " + k.dauerText(11520));
pruefe(k.dauerText(86400) === "1 day 0 h", "Singular falsch: " + k.dauerText(86400));
pruefe(k.dauerText(200000) === "2 days 7 h", "Plural falsch: " + k.dauerText(200000));

// --- Zeitzonen-Kuerzel ---
k.g = { zeitzone: "EST5EDT,M3.2.0,M11.1.0" };
pruefe(k.zonenName() === "EST/EDT", "New York falsch: " + k.zonenName());
k.g = { zeitzone: "UTC0" };
pruefe(k.zonenName() === "UTC", "UTC falsch: " + k.zonenName());
k.g = { zeitzone: "" };
pruefe(k.zonenName() === "", "leere Zone ergibt Text: " + k.zonenName());

// --- Dieselben Daten auf Deutsch: Ueberschriften, Zeilen, Werte, Komma, Zonenkuerzel ---
k = aufbau("de");
k.g = {
  version: "v0.5.4",
  freeHeap: 15432,
  heapFrag: 14,
  uptimeSec: 200000,
  rssi: -58,
  ssid: "Heimnetz",
  ip: "192.0.2.10",
  zeitOk: false,
  zeitStatus: "no network",
  zeitzone: "CET-1CEST,M3.5.0,M10.5.0/3",
  rotation: 0,
  werte: 2,
  maxWerte: 12,
  seiten: 2,
  maxSeiten: 4,
};
pruefe(k.gruppen.map((g) => g.titel).join(",") === "Netzwerk,Firmware,Uhrzeit,Anzeige",
       "deutsche Gruppen falsch: " + k.gruppen.map((g) => g.titel).join(","));
pruefe(feld("Firmware", "Läuft seit") === "2 Tagen 7 h", "deutsche Laufzeit falsch: " + feld("Firmware", "Läuft seit"));
pruefe(feld("Firmware", "Speicher frei") === "15,1 KB (14 % fragmentiert)",
       "deutscher Speicher falsch: " + feld("Firmware", "Speicher frei"));
pruefe(feld("Uhrzeit", "Zeitzone") === "MEZ/MESZ", "deutsche Zone falsch: " + feld("Uhrzeit", "Zeitzone"));
pruefe(feld("Uhrzeit", "Zuletzt gestellt") === "fehlgeschlagen", "deutscher Fehlschlag falsch");
pruefe(feld("Anzeige", "Werte") === "2 von 12", "deutsche Werte falsch: " + feld("Anzeige", "Werte"));

console.log("Geraetekasten: 29x OK (Englisch und Deutsch)");
