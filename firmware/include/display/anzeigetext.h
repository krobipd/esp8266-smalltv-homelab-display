// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef DISPLAY_ANZEIGETEXT_H
#define DISPLAY_ANZEIGETEXT_H

// Texte, die das Display selbst zeichnet, gibt es zweisprachig -- die Weboberflaeche
// uebersetzt sich selbst (data/web/js/texte.js), dafuer sind Schnittstelle und Protokoll
// durchgehend englisch. Beide Fassungen stehen nebeneinander an der Stelle, an der sie
// gebraucht werden; zwoelf Meldungen rechtfertigen keine Texttabelle.
#include "config/ConfigManager.h"

extern ConfigManager configManager;

inline const char* anzeigeText(const char* englisch, const char* deutsch) {
    return configManager.anzeigeDeutsch() ? deutsch : englisch;
}

#endif  // DISPLAY_ANZEIGETEXT_H
