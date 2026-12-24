// SPDX-License-Identifier: GPL-3.0-or-later
//
// Die Uebersetzung selbst: Sprachwahl, Platzhalter und die Meldungen der Firmware, die
// Zahlen enthalten. Dass die TABELLE vollstaendig ist, prueft tools/check_texte.py.
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import vm from "node:vm";

const basis = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const quelle = readFileSync(join(basis, "firmware/data/web/js/texte.js"), "utf8");
let anzahl = 0;
const gleich = (ist, soll, text) => {
  anzahl++;
  if (ist !== soll) {
    console.error(`FEHLGESCHLAGEN: ${text}: "${ist}" statt "${soll}"`);
    process.exit(1);
  }
};
const lade = (umgebung) => {
  const sandbox = { ...umgebung };
  vm.createContext(sandbox);
  vm.runInContext(quelle, sandbox);
  return { T: sandbox.T, uebersetze: sandbox.uebersetze, sprache: vm.runInContext("SPRACHE", sandbox) };
};
const speicher = (wert) => ({ getItem: () => wert });

// --- Sprachwahl: gemerkte Wahl vor Browser, alles Fremde wird Englisch ---
gleich(lade({}).sprache, "en", "ohne Browser");
gleich(lade({ navigator: { language: "de-AT" } }).sprache, "de", "deutscher Browser");
gleich(lade({ navigator: { language: "fr" } }).sprache, "en", "franzoesischer Browser");
gleich(lade({ navigator: { language: "de" }, localStorage: speicher("en") }).sprache, "en", "gemerkt en");
gleich(lade({ navigator: { language: "en" }, localStorage: speicher("de") }).sprache, "de", "gemerkt de");
gleich(lade({ navigator: { language: "de" }, localStorage: speicher("xx") }).sprache, "de", "Unsinn gemerkt");

// --- Uebersetzen ---
const { T } = lade({ localStorage: speicher("de") });
const en = lade({ localStorage: speicher("en") }).T;
gleich(T("Saved."), "Gespeichert.", "einfacher Text");
gleich(en("Saved."), "Saved.", "englisch bleibt");
gleich(T("# of #", 2, 12), "2 von 12", "zwei Angaben");
gleich(en("# of #", 2, 12), "2 of 12", "zwei Angaben englisch");
gleich(T("URL is too long (max 127 characters)"), "URL ist zu lang (höchstens 127 Zeichen)", "Zahl der Firmware");
gleich(T("Synchronized: 2026-01-02 07:05:09"), "Synchronisiert: 2026-01-02 07:05:09", "fuehrende Nullen");
gleich(T("Rotation only 0 to 7"), "Drehung nur 0 bis 7", "Text mit festen Zahlen");
gleich(T("no answer (-1)"), "keine Antwort (-1)", "Fehlernummer der Verbindung");
gleich(T("etwas Unbekanntes 5"), "etwas Unbekanntes 5", "Unbekanntes bleibt stehen");
gleich(T(undefined), "", "nichts ergibt nichts");
gleich(T("Not restored:"), "Nicht übernommen:", "Doppelpunkt");

// --- Feste Texte einer Seite: auch in <template>, Leerraum bleibt, <meta> stoert nicht ---
const text = (data) => ({ nodeType: 3, data });
const knoten = (tagName, kinder = [], attribute = {}, mehr = {}) => ({
  nodeType: 1,
  tagName,
  childNodes: kinder,
  getAttribute: (n) => (n in attribute ? attribute[n] : null),
  setAttribute: (n, w) => (attribute[n] = w),
  ...mehr,
});
const bau = () => {
  const t = { fest: text("\n  Edit\n"), vorlage: text("Delete"), skript: text("Edit"), hinweis: { title: "Edit" } };
  t.seite = knoten("HTML", [
    knoten("META", [], {}, { content: "width=device-width" }),
    knoten("SCRIPT", [t.skript]),
    knoten("P", [t.fest], t.hinweis),
    knoten("TEMPLATE", [], {}, { content: { childNodes: [t.vorlage] } }),
  ]);
  return t;
};
const d = bau();
lade({ localStorage: speicher("de") }).uebersetze(d.seite);
gleich(d.fest.data, "\n  Ändern\n", "fester Text");
gleich(d.vorlage.data, "Löschen", "Text in <template>");
gleich(d.hinweis.title, "Ändern", "Attribut");
gleich(d.skript.data, "Edit", "Skript bleibt unberuehrt");
const e = bau();
lade({ localStorage: speicher("en") }).uebersetze(e.seite);
gleich(e.fest.data, "\n  Edit\n", "englisch bleibt englisch");

console.log(`Sprache: ${anzahl}x OK`);
