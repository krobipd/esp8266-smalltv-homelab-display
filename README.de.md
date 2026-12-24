<div align="center">

<img src="docs/img/icon.svg" width="160" alt="Symbol von SmallTV Homelab Display">

# SmallTV Homelab Display

**Macht die GeekMagic SmallTV-Ultra zum Homelab-Display: holt sich ihre Werte selbst, Einrichtung im Browser, kein Löten**

**Release:** [![Release](https://img.shields.io/github/v/release/krobipd/esp8266-smalltv-homelab-display?sort=semver&label=Release&color=2ea44f)](https://github.com/krobipd/esp8266-smalltv-homelab-display/releases/latest) [![Downloads](https://img.shields.io/github/downloads/krobipd/esp8266-smalltv-homelab-display/smalltv-firmware.bin?label=Downloads&displayAssetName=false&color=2ea44f)](https://github.com/krobipd/esp8266-smalltv-homelab-display/releases)

**Build:** [![Build](https://github.com/krobipd/esp8266-smalltv-homelab-display/actions/workflows/build.yml/badge.svg)](https://github.com/krobipd/esp8266-smalltv-homelab-display/actions/workflows/build.yml) ![ESP8266](https://img.shields.io/badge/ESP8266-240%C3%97240-E7352C?logo=espressif&logoColor=white) ![PlatformIO](https://img.shields.io/badge/PlatformIO-6.1-FF7F00?logo=platformio&logoColor=white) [![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)

**Support:** [![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-ff5e5b?logo=ko-fi)](https://ko-fi.com/krobipd) [![PayPal](https://img.shields.io/badge/Donate-PayPal-blue.svg)](https://paypal.me/krobipd)

[English description](README.md)

</div>

---

Eigene Firmware für die **GeekMagic SmallTV-Ultra** (ESP8266, 240×240). Das Display holt seine Werte per HTTP, aus
ioBroker, einer eigenen API oder von jeder Adresse, die Text oder JSON liefert, und zeichnet sie selbst. Eingerichtet
wird alles in einer Weboberfläche auf dem Gerät. Kein Server, der etwas hinschiebt, kein MQTT, keine Cloud.

![Seite „Werte“](docs/img/values.de.png)

## Was die Firmware kann

- **Bis zu 12 Werte auf 4 Seiten**, die von selbst wechseln, mit einem, zwei oder vier Werten je Seite.
- **Jeder Wert hat eigene Adresse, eigenes Feld und eigenes Intervall.** Reiner Text wird direkt übernommen, aus JSON das
  Feld, das du angibst.
- **Eigene Darstellung je Wert:** Zahl, Balken oder beides, getrennte Schriftgrößen für Wert, Beschriftung und Einheit,
  freie Farbe.
- **Warn- und Alarmschwellen**, oben und unten. Ein Alarm holt seine Seite nach vorn.
- **Veraltet statt falsch.** Antwortet eine Quelle nicht mehr, wird der Wert als veraltet markiert und zeigt sein Alter.
- **Helligkeit** fest, über einen Datenpunkt geschaltet oder mit Nachtmodus.
- **Updates im Browser.** Das Gerät prüft jedes Abbild selbst, bevor es etwas schreibt.
- **Die Einrichtung ist sicher.** Sie liegt doppelt auf dem Gerät, übersteht Updates und lässt sich als Datei sichern.
- **Passwort auf Wunsch.** Ab Werk offen, ein leeres Passwort schaltet den Schutz wieder ab.
- **Deutsch und Englisch**, in der Weboberfläche und bei den Meldungen auf dem Display.

## Voraussetzungen

- Eine GeekMagic SmallTV-Ultra mit Werksfirmware. Sie muss nicht geöffnet werden
- WLAN mit 2,4 GHz
- Eine Quelle, die auf eine einfache HTTP-Anfrage mit einem Wert antwortet

| | |
|---|---|
| **Quellen** | ioBroker (REST-API des Web-Adapters), jede Adresse, die Text oder JSON liefert |
| **Wenig getestet** | HelloCubic Lite, technisch dieselbe Basis |
| **Geht nicht** | HTTPS, dafür reicht der Speicher des Chips nicht. Das Gerät gehört ins eigene Netz |

## Installation

1. Beide Dateien aus dem [aktuellen Release](https://github.com/krobipd/esp8266-smalltv-homelab-display/releases/latest)
   laden: `smalltv-firmware.bin` und `smalltv-littlefs.bin`.
2. Update-Seite der Werksfirmware öffnen und **zuerst die Firmware**, dann das **Dateisystem** aufspielen. Ohne die zweite
   Datei gibt es keine Weboberfläche. Stolpersteine und der Weg zurück: [BUILD.de.md](docs/BUILD.de.md).
3. Mit dem WLAN `GeekMagic` verbinden (Passwort `smalltv123`), `http://192.168.4.1` öffnen und das eigene WLAN eintragen.
4. Seite **Werte** öffnen, **Neuer Wert** wählen, Adresse eintragen und testen. Der Test läuft auf dem Gerät, damit steht
   fest, dass es die Quelle erreicht: [USAGE.de.md](docs/USAGE.de.md).

Während ein Update geschrieben wird, nicht vom Strom trennen. Dieser Chip kann nicht zur vorherigen Firmware zurück.

## Datenquellen

| Quelle | Adresse |
|---|---|
| **ioBroker**, reiner Wert | `http://<host>:8082/rest-api/v1/state/<objekt-id>/plain` |
| **ioBroker**, JSON | `http://<host>:8082/rest-api/v1/state/<objekt-id>`, Feld `val` |
| **Eigener Dienst** | jede Adresse, die Text oder JSON liefert |

## Dokumentation

| | |
|---|---|
| [HARDWARE.de.md](docs/HARDWARE.de.md) | Gerät, Chip, Speicheraufteilung, Grenzen |
| [BUILD.de.md](docs/BUILD.de.md) | Bauen, Testen, Aufspielen |
| [USAGE.de.md](docs/USAGE.de.md) | Sprache, erster Start, Werte, Seiten, Schwellen, Sicherung, Rettungsmodus |
| [API.de.md](docs/API.de.md) | HTTP- und JSON-Schnittstelle |

## Selbst bauen

Nötig ist PlatformIO 6.1.19.

```sh
cd firmware && pio run && pio run -t buildfs   # Firmware und Dateisystem
cd .. && tools/paket.sh                        # packt beides mit Prüfsummen nach dist/<version>/
tools/run_tests.sh                             # alle Tests, ohne Gerät
python3 tools/mock_api.py                      # Weboberfläche ohne Gerät: http://127.0.0.1:8099/
```

| Pfad | Inhalt |
|---|---|
| `firmware/src`, `firmware/include` | Firmware, die Logik liegt in den Headern und ist ohne Gerät prüfbar |
| `firmware/data/web` | Weboberfläche |
| `firmware/UPSTREAM.md` | was aus dem Ursprungsprojekt stammt und was neu ist |
| `tests` | Tests der Logik, der Weboberfläche und der Werkzeuge |
| `tools` | Skripte für Bau, Tests und Paket, Geräteersatz |

## Änderungen

Alle Änderungen stehen in [CHANGELOG.md](CHANGELOG.md) (englisch).

## Entwicklung unterstützen

SmallTV Homelab Display ist kostenlos und quelloffen. Wenn dir das Projekt hilft, freue ich mich über einen Kaffee:

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-ff5e5b?style=for-the-badge&logo=ko-fi)](https://ko-fi.com/krobipd)
[![PayPal](https://img.shields.io/badge/Donate-PayPal-blue.svg?style=for-the-badge)](https://paypal.me/krobipd)

## Lizenz

[GPL-3.0-or-later](LICENSE). Diese Firmware ist ein Fork von
[Times-Z/GeekMagic-Open-Firmware](https://github.com/Times-Z/GeekMagic-Open-Firmware) (GPL-3). Von dort stammen der
Gerätezugriff, das Grundgerüst des Webservers, der Rettungsmodus sowie WLAN- und Zeitfunktionen. Jenes Projekt baut auf der
Arbeit von [GeekMagicClock](https://github.com/GeekMagicClock/smalltv-ultra) auf. Nutzung auf eigenes Risiko, ohne Gewähr.
Ein unabhängiges Projekt ohne Verbindung zu GeekMagic.
