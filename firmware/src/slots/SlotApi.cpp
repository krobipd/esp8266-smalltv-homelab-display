// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Homelab-Display fuer GeekMagic SmallTV
 * Copyright (C) 2026 krobi
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "slots/SlotApi.h"

#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>  // Dateizustand fuer /api/v1/geraet

#include "project_version.h"
#include <uri/UriBraces.h>

#include "Logger.h"
#include "slots/SlotDisplay.h"
#include "slots/SlotRuntime.h"
#include "slots/SlotStore.h"
#include "web/Api.h"
#include "web/antwort.h"
#include "config/ConfigManager.h"
#include "ntp/NTPClient.h"
#include "wireless/WiFiManager.h"

// Fehlerformat-Regel: Unsere Slot-Endpunkte antworten {ok:false, error:"..."} plus
// HTTP-Status; die Basis-Endpunkte (Token, NTP, ...) antworten {status:"error",
// message:"..."}. Beides bleibt so -- die Basis umzubauen wuerde den Fork-Diff
// vergroessern. Regel fuer neuen Code: eigene Endpunkte NUR {ok,error}; wer Antworten
// der Basis auswertet, prueft res.ok/HTTP-Status statt Felder zu raten.
extern ConfigManager configManager;
extern NTPClient* ntpClient;

namespace {
Config* g_cfg = nullptr;

/// Warnhinweis fuer die Oberflaeche (z. B. "Konfiguration war unlesbar") -- gesetzt
/// beim Start, ausgeliefert mit GET /slots, bis der erste Speichervorgang gelingt.
// Lang genug fuer den laengsten Hinweis aus main.cpp. Mit 96 Zeichen fehlte bis v0.5.7
// ausgerechnet das Ende: "bitte aus einer Sicherung wiederherstellen". Die Laengen prueft
// tools/check_texte.py.
char g_ladeWarnung[160] = {0};

/// Gemeinsamer Persistenz-Schritt ALLER schreibenden Handler: speichert die
/// Konfiguration; bei Erfolg ist ein Start-Warnhinweis Geschichte, bei einem
/// Schreibfehler wird der RAM-Stand aus der (dank atomarem Speichern intakten)
/// Datei zurueckgeladen und die Fehlerantwort gesendet. Vorher existierten dafuer
/// zwei Idiome nebeneinander -- Kopie-zurueck und Datei-Reload -- und die
/// Warnungs-Loeschung war nur in einem von drei Handlern implementiert.
/// Zeitpunkt der letzten Hauptschreibung; 0 = keine Zweitschrift faellig.
uint32_t g_sicherungFaelligSeitMs = 0;
/// Soll bei der naechsten faelligen Sicherung auch die Hauptdatei neu geschrieben werden?
bool g_hauptdateiErneuern = false;
/// Abstand zwischen Haupt- und Zweitschreibung. Gross genug, dass beide nicht in
/// dieselbe Flash-Aktivitaet fallen, klein genug, dass ein Nutzer das Geraet danach
/// nicht schon wieder abgesteckt hat.
const uint32_t SICHERUNG_ABSTAND_MS = 15000;

bool persistiere(Webserver* webserver) {
    char fehler[96];
    if (SlotStore::save(*g_cfg, fehler, sizeof(fehler))) {
        g_ladeWarnung[0] = 0;
        SlotApi::merkeEingerichtet();
        SlotApi::sicherungAnfordern();
        return true;
    }
    char reloadFehler[96];
    if (!SlotStore::load(*g_cfg, reloadFehler, sizeof(reloadFehler))) {
        Logger::error(reloadFehler, "Slots");
    }
    sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, fehler);
    return false;
}

auto zustandName(SlotState z) -> const char* {
    switch (z) {
        case STATE_ALARM: return "alarm";
        case STATE_WARN: return "warn";
        default: return "ok";
    }
}
}  // namespace

void SlotApi::begin(Config* cfg) {
    g_cfg = cfg;
}

void SlotApi::setLadeWarnung(const char* text) {
    snprintf(g_ladeWarnung, sizeof(g_ladeWarnung), "%s", text == nullptr ? "" : text);
}

auto SlotApi::konfigurationSichern() -> bool {
    if (g_cfg == nullptr) {
        return false;
    }
    char fehler[96];
    if (!SlotStore::save(*g_cfg, fehler, sizeof(fehler))) {
        Logger::error(fehler, "Slots");
        return false;
    }
    g_ladeWarnung[0] = 0;
    SlotApi::merkeEingerichtet();
    // Vorgemerkt, aber auf DIESEM Weg nicht mehr ausgefuehrt: Nach einem
    // Dateisystem-Update folgt in handleOtaFinished delay(5000) + ESP.restart(), die
    // Schleife laeuft also nie wieder an und die 15 s verstreichen nicht. Die
    // Zweitschrift nach einem FS-Update entsteht stattdessen beim naechsten Start
    // ueber die !exists-Pruefung in main.cpp -- die deshalb nicht entfallen darf.
    // Der Aufruf bleibt trotzdem stehen: konfigurationSichern() wird nicht nur vom
    // OTA-Pfad benutzt, und ohne Neustart traegt er dort ganz normal.
    SlotApi::sicherungAnfordern();
    return true;
}

void SlotApi::merkeEingerichtet() {
    // Die Bedingung steht HIER und nicht bei den Aufrufern: Sonst haette jeder
    // Speicherpfad seine eigene Fassung davon, was "eingerichtet" heisst, und einer
    // liefe frueher oder spaeter auseinander. Standardwerte oder eine geaenderte
    // Helligkeit sind keine Einrichtung -- sonst meldete ein fabrikneues Geraet spaeter
    // einen Verlust, den es nie gab.
    if (g_cfg == nullptr) {
        return;
    }
    bool etwasEingerichtet = false;
    for (const auto& s : g_cfg->slots) {
        if (s.url[0] != 0) {
            etwasEingerichtet = true;
            break;
        }
    }
    if (!etwasEingerichtet) {
        return;
    }

    // Absichtlich im EEPROM und nicht im Dateisystem: Nur so laesst sich spaeter
    // "die Einrichtung ist verlorengegangen" von "das Geraet ist fabrikneu"
    // unterscheiden, wenn das Dateisystem selbst der Verursacher war. Der
    // Leerlauf-Riegel in SecureStorage::put() macht den Aufruf nach dem ersten Mal
    // kostenlos -- geschrieben wird der Sektor genau einmal im Geraeteleben.
    configManager.secure.put("cfg_eingerichtet", "1");
}

auto SlotApi::warSchonEingerichtet() -> bool {
    return configManager.secure.get("cfg_eingerichtet", "0") == "1";
}

void SlotApi::hauptdateiErneuern() {
    g_hauptdateiErneuern = true;
}

void SlotApi::sicherungAnfordern() {
    g_sicherungFaelligSeitMs = millis();
    // Der Wert 0 heisst "nichts faellig". Trifft millis() genau darauf, einfach eine
    // Millisekunde weiterruecken -- sonst unterbliebe die Zweitschrift stillschweigend.
    if (g_sicherungFaelligSeitMs == 0) {
        g_sicherungFaelligSeitMs = 1;
    }
}

void SlotApi::sicherungPruefen() {
    if (g_sicherungFaelligSeitMs == 0 || g_cfg == nullptr) {
        return;
    }
    // Solange eine Ladewarnung ansteht, wird NICHT gesichert. Ein Geraet, das dem
    // Nutzer gerade meldet "etwas ist schiefgegangen", darf seinen Notstand nicht
    // ueber die letzte gute Kopie schreiben -- sonst zerstoerte die Zweitschrift
    // genau das, wofuer sie da ist. Der Auftrag bleibt vorgemerkt.
    //
    // Speichert der Nutzer nach der Warnung bewusst etwas, loescht persistiere()
    // die Warnung VOR sicherungAnfordern(); dann greift dieser Riegel nicht mehr,
    // und sein Stand wird zur neuen Zweitschrift. Genau so soll es sein.
    if (g_ladeWarnung[0] != 0) {
        return;
    }
    if (!elapsed(millis(), g_sicherungFaelligSeitMs, SICHERUNG_ABSTAND_MS)) {
        return;
    }
    g_sicherungFaelligSeitMs = 0;

    // Zuerst die Hauptdatei, falls vorgemerkt (erster Start nach einem
    // Dateisystem-Update): Ihr urspruenglicher Schreibvorgang fiel unmittelbar hinter
    // zwei Megabyte Flash-Programmierung. Dieser hier faellt in den Leerlauf.
    if (g_hauptdateiErneuern) {
        g_hauptdateiErneuern = false;
        char fehler[96];
        if (!SlotStore::save(*g_cfg, fehler, sizeof(fehler))) {
            Logger::error(fehler, "Slots");
        }
    }

    SlotStore::sicherungSchreiben(*g_cfg);
}

void handleSlotsGet(Webserver* webserver) {
    if (g_cfg == nullptr) {
        sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, "Configuration not loaded");
        return;
    }

    JsonDocument doc;
    configToDoc(*g_cfg, doc);
    // Ein Startproblem (unlesbare Konfigurationsdatei) sichtbar machen: Die Oberflaeche
    // zeigt den Hinweis an, statt so zu tun, als waere die leere Konfiguration gewollt.
    if (g_ladeWarnung[0] != 0) {
        doc["warnung"] = g_ladeWarnung;
    }
    // Die Grenzen mitliefern, statt sie in der Oberflaeche noch einmal als Zahl zu
    // hinterlegen: Sie standen bisher in der Firmware, im Formular und im Mock
    // nebeneinander und konnten auseinanderlaufen (B8).
    JsonObject l = doc["limits"].to<JsonObject>();
    l["url"] = URL_LEN - 1;
    l["label"] = LABEL_LEN - 1;
    l["field"] = FIELD_LEN - 1;
    l["unit"] = UNIT_LEN - 1;
    l["slots"] = MAX_SLOTS;
    l["pages"] = MAX_PAGES;
    l["refreshMin"] = REFRESH_SEC_MIN;
    l["refreshMax"] = REFRESH_SEC_MAX;
    l["rotateMin"] = ROTATE_SEC_MIN;
    l["rotateMax"] = ROTATE_SEC_MAX;
    l["decimalsMax"] = DECIMALS_MAX;
    l["hellSecMin"] = HELL_SEC_MIN;
    l["hellSecMax"] = HELL_SEC_MAX;
    l["textStufeMin"] = MIN_TEXT_STUFE;
    l["textStufeMax"] = MAX_TEXT_STUFE;
    sendeJson(webserver, HTTP_CODE_OK, doc);
}

void handleSlotsSave(Webserver* webserver) {
    if (g_cfg == nullptr) {
        sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, "Configuration not loaded");
        return;
    }
    if (!webserver->raw().hasArg("plain") || webserver->raw().arg("plain").length() == 0) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Empty request");
        return;
    }

    // Referenz statt Kopie: arg() liefert bereits eine Referenz, eine Kopie waere
    // der komplette Anfragekoerper ein zweites Mal im Heap.
    const String& koerper = webserver->raw().arg("plain");

    // EINMAL parsen -- Index und Slot-Daten kommen aus demselben Dokument. Frueher wurde
    // der Koerper zweimal gelesen, was zwei JSON-Speicherbereiche fuer eine Zahl kostete.
    JsonDocument doc;
    if (deserializeJson(doc, koerper)) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Request is not valid JSON");
        return;
    }
    const int index = doc["index"] | -1;
    if (index < 0 || index >= (int)MAX_SLOTS) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Slot number out of range");
        return;
    }

    Slot neu = {};
    char fehler[96];
    if (!slotFromDoc(doc, *g_cfg, (uint8_t)index, neu, fehler, sizeof(fehler))) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, fehler);
        return;
    }

    // Schlaegt das Schreiben fehl, stellt persistiere() den RAM-Stand aus der
    // unangetasteten Datei wieder her -- Datei und Speicher laufen nie auseinander.
    g_cfg->slots[index] = neu;
    if (!persistiere(webserver)) {
        return;
    }

    // Alte Messwerte gehoeren zur alten Adresse -- sie duerfen nicht weiterleben.
    SlotRuntime::zuruecksetzen((uint8_t)index);
    // Beschriftung, Platz oder Darstellung koennen sich geaendert haben -- das erkennt
    // der Kachelvergleich nicht, er sieht nur Werte. Also alles neu zeichnen.
    SlotDisplay::neuZeichnen();
    Logger::info("Slot saved");

    JsonDocument antwort;
    setzeErgebnis(antwort, true, "Value saved");
    sendeJson(webserver, HTTP_CODE_OK, antwort);
}

void handleSlotsDelete(Webserver* webserver) {
    if (!requireBearerToken(webserver)) {
        return;
    }
    if (g_cfg == nullptr) {
        sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, "Configuration not loaded");
        return;
    }

    // Platzhalter-Wert der UriBraces-Route. NUR Ziffern akzeptieren: toInt() macht
    // aus "abc" eine 0 -- ein Tippfehler in der URL wuerde sonst still Slot 0 loeschen.
    const String& roh = webserver->raw().pathArg(0);
    if (roh.length() == 0 || roh.length() > 2) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Slot number is not valid");
        return;
    }
    for (size_t z = 0; z < roh.length(); z++) {
        if (roh[z] < '0' || roh[z] > '9') {
            sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Slot number is not valid");
            return;
        }
    }
    const int index = roh.toInt();
    if (index >= (int)MAX_SLOTS) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Slot number out of range");
        return;
    }

    g_cfg->slots[index] = Slot{};
    if (!persistiere(webserver)) {
        return;
    }
    SlotRuntime::zuruecksetzen((uint8_t)index);
    // Ohne dies bliebe die Kachel des geloeschten Slots mit ihrem alten Wert stehen.
    SlotDisplay::neuZeichnen();

    JsonDocument doc;
    setzeErgebnis(doc, true, "Value deleted");
    sendeJson(webserver, HTTP_CODE_OK, doc);
}

void handleSlotsTest(Webserver* webserver) {
    if (!webserver->raw().hasArg("plain")) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Empty request");
        return;
    }

    JsonDocument anfrage;
    if (deserializeJson(anfrage, webserver->raw().arg("plain"))) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Request is not valid JSON");
        return;
    }
    const char* url = anfrage["url"] | "";

    // Gemeinsamer Puffer des Abrufwegs -- gleiche Grenze wie im Betrieb (KOERPER_MAX),
    // sonst lehnte der Assistent Antworten ab, die der Betrieb lesen koennte.
    char* vorschau = SlotRuntime::scratchPuffer();
    char fehler[FEHLER_LEN];
    int status = 0;
    const bool ok = SlotRuntime::probe(url, status, vorschau, KOERPER_MAX, fehler,
                                       sizeof(fehler));

    JsonDocument doc;
    setzeErgebnis(doc, ok, ok ? "Address reachable" : fehler);
    doc["httpStatus"] = status;
    // ArduinoJson 7 KOPIERT auch einen const char* ins Dokument (anders als Fassung 6,
    // auf die dieser Kommentar frueher baute). Die Vorschau liegt also kurz doppelt im
    // Heap -- bewusst hingenommen: KOERPER_MAX ist ein Kilobyte, und der Assistent
    // laeuft nur, wenn ein Mensch auf "Testen" drueckt.
    doc["preview"] = ok ? static_cast<const char*>(vorschau) : "";

    // Feldnamen nur anbieten, wenn die Antwort wirklich ein JSON-Objekt ist -- sonst
    // waehlt der Nutzer im Assistenten ein Feld, das es gar nicht gibt.
    JsonArray felder = doc["fields"].to<JsonArray>();
    if (ok) {
        JsonDocument antwort;
        // Als const char* parsen: Mit char* wuerde ArduinoJson IN-SITU parsen und den
        // Puffer mit Terminatoren zerschreiben -- den die Antwort oben per Zeiger traegt.
        if (!deserializeJson(antwort, static_cast<const char*>(vorschau)) &&
            antwort.is<JsonObject>()) {
            uint8_t n = 0;
            for (JsonPairConst kv : antwort.as<JsonObjectConst>()) {
                if (n++ >= 20) {
                    break;
                }
                felder.add(kv.key().c_str());
            }
        }
    }

    sendeJson(webserver, HTTP_CODE_OK, doc);
}

void handleSlotsStatus(Webserver* webserver) {
    if (g_cfg == nullptr) {
        sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, "Configuration not loaded");
        return;
    }

    JsonDocument doc;

    // Zustand des Geraets: dieselben Zahlen, die frueher alle zehn Sekunden ins
    // Protokoll geschrieben wurden und dort alles andere verdraengten (E11). Hier
    // holt sie ab, wer sie sehen will -- die Werte-Seite zeigt sie unter der Uebersicht.
    JsonObject g = doc["geraet"].to<JsonObject>();
    // Die Firmware-Version als echte Auskunft. Bis v0.4.3 war sie nur aus der
    // Cache-Kennung der Oberflaeche abzulesen -- und die haengt seit v0.5.0 am Inhalt
    // des Dateisystems, nicht mehr an der Version.
    g["version"] = PROJECT_VER_STR;
    g["freeHeap"] = ESP.getFreeHeap();              // NOLINT(readability-static-accessed-through-instance)
    g["heapFrag"] = ESP.getHeapFragmentation();     // NOLINT(readability-static-accessed-through-instance)
    g["uptimeSec"] = millis() / 1000U;
    g["rssi"] = WiFi.RSSI();

    JsonArray slots = doc["slots"].to<JsonArray>();

    for (uint8_t i = 0; i < MAX_SLOTS; i++) {
        const Slot& s = g_cfg->slots[i];
        JsonObject o = slots.add<JsonObject>();
        o["index"] = i;

        if (!s.enabled || s.url[0] == 0) {
            o["enabled"] = false;
            continue;
        }

        const SlotLaufzeit& l = SlotRuntime::laufzeit(i);
        o["enabled"] = true;
        o["label"] = s.label;
        o["unit"] = s.unit;
        o["stale"] = SlotRuntime::veraltet(i);
        o["failCount"] = l.fehlversuche;

        if (l.hatDaten) {
            o["ok"] = l.fehlversuche == 0;
            o["value"] = l.wert;
            o["state"] = zustandName(l.zustand);
            o["ageSec"] = SlotRuntime::alterSek(i);
        } else {
            o["ok"] = false;
        }
        if (l.fehler[0] != 0) {
            o["error"] = l.fehler;
        }
    }

    sendeJson(webserver, HTTP_CODE_OK, doc);
}

void handleSlotsSettings(Webserver* webserver) {
    if (g_cfg == nullptr) {
        sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, "Configuration not loaded");
        return;
    }
    if (!webserver->raw().hasArg("plain")) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Empty request");
        return;
    }

    JsonDocument doc;
    if (deserializeJson(doc, webserver->raw().arg("plain"))) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "Request is not valid JSON");
        return;
    }

    // settingsFromDoc ist transaktional: Bei Ablehnung ist g_cfg garantiert unveraendert,
    // ein Rollback ist dafuer nicht mehr noetig (frueher wurde waehrend der Pruefung
    // zugewiesen und hier nur ein Teil der Felder zurueckgestellt -- die Liste driftete).
    char fehler[96];
    if (!settingsFromDoc(doc, *g_cfg, fehler, sizeof(fehler))) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, fehler);
        return;
    }

    if (!persistiere(webserver)) {
        return;
    }

    // Neue Schalter-Adresse, neuer Anlauf -- der Rueckzug der alten gilt nicht weiter.
    SlotRuntime::hellZuruecksetzen();
    SlotDisplay::helligkeitAnwenden();
    SlotDisplay::neuZeichnen();
    Logger::info("Page settings saved");

    JsonDocument antwort;
    setzeErgebnis(antwort, true, "Settings saved");
    sendeJson(webserver, HTTP_CODE_OK, antwort);
}

// Ganze Konfiguration auf einmal uebernehmen (Wiederherstellung einer Sicherung).
//
// Vorher lief das ueber Einzelaufrufe: bis zu zwoelf Loeschungen, die Einstellungen und
// bis zu zwoelf Anlagen -- fuenfundzwanzig Anfragen, von denen JEDE die Konfiguration in
// den Flash schrieb. Zwischen zwei Anfragen war der Bestand ausserdem halb entfernt und
// halb angelegt; brach der Vorgang dort ab, blieb genau das stehen.
//
// Jetzt: einmal pruefen, einmal uebernehmen, einmal schreiben. Der Einzelweg bleibt
// bestehen -- eine aeltere Oberflaeche im Fenster zwischen den beiden Flashs benutzt ihn
// weiter, und fuer das Aendern eines einzelnen Werts ist er der richtige.
void handleSlotsRestore(Webserver* webserver) {
    if (g_cfg == nullptr) {
        sendeFehler(webserver, HTTP_CODE_INTERNAL_ERROR, "Configuration not loaded");
        return;
    }

    JsonDocument doc;
    if (!leseJsonKoerper(webserver, doc)) {
        return;
    }
    if (!doc["slots"].is<JsonArrayConst>()) {
        sendeFehler(webserver, HTTP_CODE_BAD_REQUEST, "The backup has no list of values");
        return;
    }

    // Direkt in den laufenden Bestand schreiben und ueber persistiere() sichern: Der
    // Helfer laedt bei einem Schreibfehler den Stand aus der (atomar geschriebenen und
    // damit intakten) Datei zurueck und antwortet selbst. Eine zweite Config im Speicher
    // zu halten haette 3,2 KB dauerhaft gekostet -- ein Zehntel des freien Speichers
    // fuer einen Vorgang, den ein Mensch alle paar Monate ausloest.
    configFromDoc(doc, *g_cfg);
    if (!persistiere(webserver)) {
        return;
    }

    // Jeder Platz hat jetzt einen anderen Wert -- alle Laufzeitstaende verwerfen,
    // sonst stuende an einer Kachel noch die Messung ihres Vorgaengers.
    for (uint8_t i = 0; i < MAX_SLOTS; i++) {
        SlotRuntime::zuruecksetzen(i);
    }
    SlotRuntime::hellZuruecksetzen();
    SlotDisplay::helligkeitAnwenden();
    SlotDisplay::neuZeichnen();

    uint8_t anzahl = 0;
    for (const auto& s : g_cfg->slots) {
        if (s.url[0] != 0) anzahl++;
    }
    Logger::info("Configuration restored from a backup", "Slots");

    JsonDocument antwort;
    setzeErgebnis(antwort, true, "Backup restored");
    antwort["werte"] = anzahl;
    sendeJson(webserver, HTTP_CODE_OK, antwort);
}

// Alles, was die Startseite ueber das Geraet zeigt, in EINEM leichten Aufruf: Version,
// Speicher, Laufzeit, Netz, Uhrzeit, Belegung. Bewusst getrennt von /slots/status --
// der ruft die Datenquellen ab, und die Startseite hat damit nichts zu schaffen.
void handleGeraet(Webserver* webserver) {
    JsonDocument doc;
    setzeErgebnis(doc, true, "Device state");

    doc["version"] = PROJECT_VER_STR;
    doc["freeHeap"] = ESP.getFreeHeap();           // NOLINT(readability-static-accessed-through-instance)
    doc["heapFrag"] = ESP.getHeapFragmentation();  // NOLINT(readability-static-accessed-through-instance)
    doc["uptimeSec"] = millis() / 1000U;

    const bool verbunden = WiFiManager::isConnected();
    doc["verbunden"] = verbunden;
    doc["rssi"] = WiFi.RSSI();
    doc["ssid"] = verbunden ? WiFiManager::getConnectedSSID() : "";
    doc["ip"] = WiFi.localIP().toString();

    if (ntpClient != nullptr) {
        doc["zeitOk"] = ntpClient->lastSyncOk();
        doc["zeitStatus"] = ntpClient->lastStatus();
    }
    doc["zeitzone"] = NTPClient::zeitzone();
    doc["rotation"] = configManager.getLCDRotationSafe();

    // ---- Zustand des Speichers ----
    //
    // Am 07.09.2026 verschwand die Einrichtung nach 18 Stunden ohne Strom, und keine
    // dieser Zahlen war abrufbar: Der Startgrund und die echte Flash-Groesse standen
    // nur im Rettungsmodus, und welche Dateien ueberhaupt existieren, konnte man gar
    // nicht erfragen. Damit liess sich "Datei fehlt" nicht von "Geraet ist neu"
    // unterscheiden -- die Ursachensuche hing an einem Ringpuffer, der laengst
    // ueberschrieben war.
    doc["resetGrund"] = ESP.getResetReason();  // NOLINT(readability-static-accessed-through-instance)
    // Weichen die beiden ab, passt das Flash-Layout nicht zur Hardware -- dann steht
    // das Dateisystem woanders, als der Linker annimmt.
    doc["flashEcht"] = ESP.getFlashChipRealSize();  // NOLINT(readability-static-accessed-through-instance)
    doc["flashKonfiguriert"] = ESP.getFlashChipSize();  // NOLINT(readability-static-accessed-through-instance)

    FSInfo fsInfo;
    if (LittleFS.info(fsInfo)) {
        doc["fsGesamt"] = fsInfo.totalBytes;
        // Liegt der belegte Platz deutlich ueber der Summe der Oberflaechen-Dateien,
        // OBWOHL die Einrichtung fehlt, dann liegt sie als verwaister Block noch im
        // Flash und wurde nur nicht mehr gefunden.
        doc["fsBelegt"] = fsInfo.usedBytes;
    }

    JsonObject dateien = doc["dateien"].to<JsonObject>();
    struct { const char* name; const char* pfad; } zuPruefen[] = {
        {"slots", "/slots.json"},
        {"slotsSicherung", "/slots.bak.json"},
        {"slotsDefekt", "/slots.json.defekt"},
        {"slotsTemp", "/slots.json.tmp"},
        {"config", "/config.json"},
    };
    for (const auto& d : zuPruefen) {
        File f = LittleFS.open(d.pfad, "r");
        if (f) {
            dateien[d.name] = f.size();
            f.close();
        } else {
            // null statt 0: "gibt es nicht" ist etwas anderes als "ist leer", und
            // genau diese Unterscheidung fehlte bei der Ursachensuche.
            dateien[d.name] = nullptr;
        }
    }

    uint8_t werte = 0;
    uint8_t seitenMaske = 0;
    if (g_cfg != nullptr) {
        for (const auto& s : g_cfg->slots) {
            if (s.url[0] == 0) continue;
            werte++;
            if (s.enabled && s.page >= 1 && s.page <= MAX_PAGES) {
                seitenMaske = (uint8_t)(seitenMaske | (1U << (s.page - 1)));
            }
        }
    }
    uint8_t seiten = 0;
    for (uint8_t i = 0; i < MAX_PAGES; i++) {
        if ((seitenMaske & (1U << i)) != 0) seiten++;
    }
    doc["werte"] = werte;
    doc["maxWerte"] = MAX_SLOTS;
    doc["seiten"] = seiten;
    doc["maxSeiten"] = MAX_PAGES;

    sendeJson(webserver, HTTP_CODE_OK, doc);
}

/// Rundet eine Dateigroesse auf ganze Bloecke auf -- so belegt LittleFS sie wirklich.
static auto aufBloecke(uint32_t groesse, uint32_t block) -> uint32_t {
    if (block == 0) {
        return groesse;
    }
    return ((groesse + block - 1) / block) * block;
}

/// Summiert einen Ordner samt Unterordnern: Anzahl und Bytes.
///
/// Die erste Fassung ueberSPRANG Unterordner, statt hineinzugehen -- und damit fehlten
/// /web/css und /web/js, also der groesste Teil der Oberflaeche. Der daraus gerechnete
/// "ueberhang" meldete am echten Geraet 334 KB verwaiste Daten, die es nicht gab.
/// Eine Diagnose, die systematisch zu wenig zaehlt, erzeugt genau den Fehlalarm, gegen
/// den sie gebaut wurde.
static void ordnerSumme(const String& pfad, uint16_t& anzahl, uint32_t& bytes,
                       uint32_t& bytesGerundet, uint32_t block, uint8_t tiefe) {
    // Deckel gegen unbegrenzte Rekursion auf einem Stapel von wenigen Kilobyte. Die
    // Oberflaeche liegt zwei Ebenen tief; vier ist reichlich Luft.
    const uint8_t TIEFE_MAX = 4;
    if (tiefe > TIEFE_MAX) {
        return;
    }
    Dir d = LittleFS.openDir(pfad.c_str());
    while (d.next()) {
        if (d.isDirectory()) {
            ordnerSumme(pfad + "/" + d.fileName(), anzahl, bytes, bytesGerundet, block,
                        static_cast<uint8_t>(tiefe + 1));
            continue;
        }
        anzahl++;
        const auto groesse = static_cast<uint32_t>(d.fileSize());
        bytes += groesse;
        bytesGerundet += aufBloecke(groesse, block);
    }
}

/// GET /api/v1/dateien -- was liegt wirklich auf dem Dateisystem?
///
/// Am 07.09.2026 war genau das nicht erfragbar. "Die Einrichtung fehlt" liess sich
/// nicht von "das Geraet ist neu" trennen, und ob im Flash noch ein verwaister Block
/// steckt, war ueberhaupt nicht feststellbar. Deshalb rechnet das Geraet den
/// Vergleich hier selbst: belegt gegen die Summe aller Dateien.
void handleDateien(Webserver* webserver) {
    JsonDocument doc;
    setzeErgebnis(doc, true, "Files");

    uint32_t summeAlle = 0;
    uint32_t summeBloecke = 0;
    uint16_t anzahlAlle = 0;

    // Die Blockgroesse zuerst: Ohne sie laesst sich nicht sagen, wie viel vom belegten
    // Platz blosse Aufrundung ist -- und ohne diese Trennung ertraenkt die Rundung
    // jedes echte Signal. Genau darauf bin ich am 07.09.2026 selbst hereingefallen.
    FSInfo fsInfo;
    const bool fsOk = LittleFS.info(fsInfo);
    const uint32_t block = fsOk ? static_cast<uint32_t>(fsInfo.blockSize) : 0U;

    // Wurzelverzeichnis einzeln -- dort liegen die Konfigurationsdateien, und genau
    // deren Vorhandensein ist die Frage. Ordner nur als Summe, aber REKURSIV ueber alle
    // Unterordner: /web hat 27 Dateien in drei Ebenen, die einzeln aufzufuehren waere
    // auf diesem Chip verschwendeter Heap -- sie wegzulassen macht die Summe falsch.
    JsonArray dateien = doc["dateien"].to<JsonArray>();
    JsonArray ordner = doc["ordner"].to<JsonArray>();
    Dir wurzel = LittleFS.openDir("/");
    while (wurzel.next()) {
        const String name = wurzel.fileName();
        if (wurzel.isDirectory()) {
            uint16_t anzahl = 0;
            uint32_t bytes = 0;
            uint32_t gerundet = 0;
            ordnerSumme("/" + name, anzahl, bytes, gerundet, block, 1);
            summeBloecke += gerundet;
            JsonObject o = ordner.add<JsonObject>();
            o["name"] = name;
            o["anzahl"] = anzahl;
            o["groesse"] = bytes;
            summeAlle += bytes;
            anzahlAlle = static_cast<uint16_t>(anzahlAlle + anzahl);
            continue;
        }
        JsonObject o = dateien.add<JsonObject>();
        o["name"] = name;
        o["groesse"] = static_cast<uint32_t>(wurzel.fileSize());
        summeAlle += static_cast<uint32_t>(wurzel.fileSize());
        summeBloecke += aufBloecke(static_cast<uint32_t>(wurzel.fileSize()), block);
        anzahlAlle++;
    }

    doc["anzahl"] = anzahlAlle;
    doc["summe"] = summeAlle;
    doc["summeBloecke"] = summeBloecke;

    if (fsOk) {
        doc["fsGesamt"] = fsInfo.totalBytes;
        doc["fsBelegt"] = fsInfo.usedBytes;
        doc["blockGroesse"] = fsInfo.blockSize;
        // Der eigentliche Befund -- und zwar gegen die GERUNDETE Summe, nicht gegen die
        // rohe: LittleFS belegt je Datei ganze Bloecke, das allein macht hier gut
        // 200 KB aus. Wer dagegen die rohen Bytes vergleicht, sieht immer einen riesigen
        // Ueberhang und haelt Rundung fuer verwaiste Daten. Was danach noch uebrig
        // bleibt, sind vor allem die Metadatenpaare der Ordner; auffaellig wird es
        // erst, wenn der Rest ueber die Zeit WAECHST. Die Bewertung bleibt beim
        // Menschen, das Geraet liefert die Zahlen.
        doc["ueberhang"] = fsInfo.usedBytes > summeBloecke
                               ? static_cast<uint32_t>(fsInfo.usedBytes - summeBloecke)
                               : 0U;
    }

    sendeJson(webserver, HTTP_CODE_OK, doc);
}

void SlotApi::registerRoutes(Webserver* webserver) {
    geschuetzt(webserver, "/api/v1/slots", HTTP_GET, handleSlotsGet);
    geschuetzt(webserver, "/api/v1/slots", HTTP_POST, handleSlotsSave);
    geschuetzt(webserver, "/api/v1/slots/test", HTTP_POST, handleSlotsTest);
    geschuetzt(webserver, "/api/v1/slots/status", HTTP_GET, handleSlotsStatus);
    geschuetzt(webserver, "/api/v1/slots/settings", HTTP_POST, handleSlotsSettings);
    geschuetzt(webserver, "/api/v1/slots/restore", HTTP_POST, handleSlotsRestore);
    geschuetzt(webserver, "/api/v1/geraet", HTTP_GET, handleGeraet);
    geschuetzt(webserver, "/api/v1/dateien", HTTP_GET, handleDateien);

    // Loeschen adressiert den Slot ueber die URL (/api/v1/slots/<i>) mit einem
    // Platzhalter (UriBraces) -- EINE Route statt zwoelf einzeln registrierter
    // (jede kostete dauerhaft Handler + Pfad-String + zwei std::function im Heap,
    // zusammen gut ein Kilobyte). Der Handler prueft den Platzhalter selbst.
    webserver->raw().on(UriBraces("/api/v1/slots/{}"), HTTP_DELETE,
                        [webserver]() { handleSlotsDelete(webserver); });
}
