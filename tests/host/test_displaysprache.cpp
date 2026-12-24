// SPDX-License-Identifier: GPL-3.0-or-later
// Host-Test der Sprache auf dem Display -- gegen Dateisystem- und EEPROM-Attrappe
// (Aufruf wie test_securestorage.cpp, siehe tools/run_tests.sh).
//
// Bis v0.5.7 war das Display immer deutsch, neue Geraete beginnen seit v0.6.0 englisch.
// Geprueft wird die Entscheidung beim ersten Start mit der neuen Firmware: Wer schon
// etwas eingerichtet hat, behaelt Deutsch, und zwar dauerhaft -- und die Wahl eines neuen
// Geraets kippt nicht um, sobald dort Werte eingerichtet werden.
#include "pruefe.h"

#include "../../firmware/src/config/SecureStorage.cpp"  // NOLINT(bugprone-suspicious-include)
#include "../../firmware/src/config/ConfigManager.cpp"  // NOLINT(bugprone-suspicious-include)

namespace {
const char* const ALTE_DATEI = "{\"lcd_rotation\":4,\"ntp_server\":\"pool.ntp.org\"}";

void neuesGeraet() {
    EEPROM.setzeGroesse(2048, 0xFF);
    LittleFS.leeren();
}

/// Ein Start des Geraets: laden und nachsehen, welche Sprache gilt.
bool deutschNachStart() {
    ConfigManager c("/config.json");
    c.load();
    return c.anzeigeDeutsch();
}
}  // namespace

int main() {
    // --- Fabrikneu, noch keine Datei: Englisch ---
    neuesGeraet();
    PRUEFE(!deutschNachStart());

    // --- Update eines eingerichteten Geraets: Deutsch, auch bei nur einer der Kopien ---
    for (const char* datei : {"/slots.json", "/slots.bak.json"}) {
        neuesGeraet();
        LittleFS.lege("/config.json", ALTE_DATEI);
        LittleFS.lege(datei, "{}");
        PRUEFE(deutschNachStart());
        // Festgehalten: Es haengt danach nicht mehr an den Dateien.
        LittleFS.remove(datei);
        PRUEFE(deutschNachStart());
        PRUEFE(LittleFS.inhalt("/config.json").find("pool.ntp.org") != std::string::npos);
    }

    // --- Datei da, aber nichts eingerichtet: Englisch, und das bleibt so ---
    neuesGeraet();
    LittleFS.lege("/config.json", ALTE_DATEI);
    PRUEFE(!deutschNachStart());
    LittleFS.lege("/slots.json", "{}");
    PRUEFE(!deutschNachStart());

    // --- Eigene Wahl: gilt nach dem Neustart, Unsinn aendert nichts ---
    {
        ConfigManager c("/config.json");
        c.load();
        PRUEFE(c.setAnzeigeSprache("de"));
        PRUEFE(!c.setAnzeigeSprache("fr"));
        PRUEFE(!c.setAnzeigeSprache(nullptr));
        PRUEFE(c.anzeigeDeutsch());
        PRUEFE(c.save());
    }
    PRUEFE(deutschNachStart());

    printf("Displaysprache: OK\n");
    return 0;
}
