#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Prueft, dass die Oberflaeche in Englisch und Deutsch vollstaendig ist.

Gemeldet werden: ein Text ohne deutsche Fassung (Seiten, Skripte, Fehlermeldungen der
Firmware), eine Uebersetzung, die niemand benutzt, und deutscher Text ausserhalb der
Tabelle in data/web/js/texte.js -- auch in den Texten der Firmware. Dazu zwei Abgleiche,
die am selben Wortlaut haengen: Der Mock antwortet woertlich wie die Firmware, und jede
Meldung passt in den Puffer, durch den sie laeuft (abgeschnitten faende sie keine Uebersetzung).
"""
import glob
import json
import os
import re
import sys
from html.parser import HTMLParser

BASIS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "firmware")
WEB = os.path.join(sys.argv[1] if len(sys.argv) > 1 else os.path.join(BASIS, "data"), "web")

# In beiden Sprachen gleich oder nur ein Wert, ein Name, ein Zeichen.
GLEICH = {"SmallTV Homelab-Display", "GeekMagic Open Firmware", "Ko-fi", "PayPal", "Placeholder title", "Update",
          "Status:", "Firmware", "Version", "English", "Deutsch", "s", "true", "on", "an", "/plain", "DE", "·",
          "pool.ntp.org", "CET-1CEST,M3.5.0,M10.5.0/3", "http://192.0.2.10:8082/rest-api/v1/state/…/plain"}
# Antworten der Firmware, die die Oberflaeche nicht anzeigt: Erfolgsmeldungen mit eigenem
# Text auf der Seite und der Rettungsmodus, der ohne diese Oberflaeche laeuft.
NICHT_GEZEIGT = {"Missing JSON body", "Invalid JSON", "Not found",
                 # Gruende beim Laden der Einrichtung, stehen nur im Protokoll (SlotStore)
                 "configuration not readable", "configuration file is empty", "empty configuration",
                 "configuration file is implausibly large", "configuration is not valid JSON"}
# Von der Firmware aus Teilen zusammengesetzt, deshalb nicht als Ganzes zu finden.
ZUSAMMENGESETZT = {"Update OK (# bytes)", "no answer (-#)"}

fehler = []


def lies(pfad):
    with open(pfad, encoding="utf-8") as f:
        return f.read()


def ohne_kommentare(text, js=False):
    zeichenketten = r'"(?:\\.|[^"\\\n])*"' + (r"|'(?:\\.|[^'\\\n])*'|`(?:\\.|[^`\\])*`" if js else "")
    return re.sub(zeichenketten + r"|//[^\n]*|/\*.*?\*/",
                  lambda m: re.sub(r"[^\n]", " ", m[0]) if m[0][0] == "/" else m[0], text, flags=re.S)


def schluessel(text):
    return re.sub(r"%0?\d*[ud]", "#", text)


class Seite(HTMLParser):
    def __init__(self):
        super().__init__()
        self.texte, self.aus = set(), 0

    def handle_starttag(self, tag, attrs):
        self.aus += tag in ("script", "style")
        for k, v in attrs:
            if k in ("title", "placeholder", "aria-label") and v:
                self.texte.add(v)

    def handle_endtag(self, tag):
        self.aus -= tag in ("script", "style")

    def handle_data(self, data):
        t = " ".join(data.split())
        if t and not self.aus and re.search(r"[A-Za-z]", t):
            self.texte.add(t)


tabelle = lies(os.path.join(WEB, "js", "texte.js"))
DE = json.loads(re.search(r"const DE = (\{.*?\n\});", tabelle, re.S).group(1))

seite, skript = Seite(), set()
AUFRUF = r"""\bT\(\s*(?:"((?:\\.|[^"\\])*)"|'((?:\\.|[^'\\])*)')"""
quellen = {p: re.sub(r"<!--.*?-->", "", lies(p), flags=re.S) for p in glob.glob(os.path.join(WEB, "*.html"))}
for text in quellen.values():
    seite.feed(text)
for p in glob.glob(os.path.join(WEB, "js", "*.js")):
    if not p.endswith(("alpinejs.min.js", "texte.js", "md5.js")):
        quellen[p] = ohne_kommentare(lies(p), js=True)
for text in quellen.values():
    skript |= {a or b for a, b in re.findall(AUFRUF, text)}
    # T(bedingung ? "a" : "b") und T(x || "b"): alle Texte bis zur schliessenden Klammer
    for rumpf in re.findall(r"\bT\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)", text):
        skript |= {a or b for a, b in re.findall(r"""[?:|]\s*\(?\s*(?:"([^"]{4,})"|'([^']{4,})')""", rumpf)}

firmware, literale = set(), set()
for p in glob.glob(os.path.join(BASIS, "src", "**", "*.cpp"), recursive=True) + \
        glob.glob(os.path.join(BASIS, "include", "**", "*.h"), recursive=True):
    text = ohne_kommentare(lies(p))
    text = re.sub(r'"\s*\n\s*"', "", text)  # ueber Zeilen verteilte Texte zusammensetzen
    literale |= {schluessel(t) for t in re.findall(r'"((?:\\.|[^"\\\n])+)"', text)}
    if not p.endswith("RescueMode.cpp"):
        for ruf in (r"sendeFehler(?:Status)?\([^;]*?", r"setErr\([^;\"]*?", r"merkeFehler\(", r"setLadeWarnung\(\s*"):
            firmware |= {schluessel(t) for t in re.findall(ruf + r'"([^"]{4,})"', text)}
    text = re.sub(r"anzeigeText\([^;]*?\)", "", text)
    for t in re.findall(r'"([^"\n]*)"', text):
        if " " in t and re.search(r"\b(nicht|kein|keine|ist|der|die|das|wurde|fehlt|und|Geraet|Werte|Neustart)\b", t) \
                and "PROJECT_VER" not in t and "Anzeigetext" not in t:
            fehler.append("deutscher Text in der Firmware (%s): %s" % (os.path.basename(p), t[:80]))

if len(seite.texte) < 100 or len(skript) < 80 or len(firmware) < 40:
    fehler.append("zu wenige Texte gefunden, die Pruefung selbst ist kaputt (%d/%d/%d)"
                  % (len(seite.texte), len(skript), len(firmware)))
for name, menge in (("Seite", seite.texte - GLEICH), ("Skript", skript - GLEICH),
                    ("Firmware", firmware - NICHT_GEZEIGT)):
    for t in sorted(menge):
        if t not in DE and re.sub(r"\d+", "#", t) not in DE:
            fehler.append("%s: keine deutsche Fassung fuer %r" % (name, t))
benutzt = seite.texte | skript | firmware | literale | ZUSAMMENGESETZT
benutzt |= {re.sub(r"\d+", "#", t) for t in benutzt}
for t in sorted(set(DE) - benutzt):
    fehler.append("Uebersetzung ohne Verwendung: %r" % t)
for p, text in quellen.items():
    for zeile in text.split("\n"):
        ohne = re.sub(r"ä ö ü|ß and °|umlauts", "", zeile)
        if re.search(r"[äöüßÄÖÜ„]", ohne) and "DISPLAY_ZEICHEN" not in zeile:
            fehler.append("deutscher Text in %s: %s" % (os.path.basename(p), zeile.strip()[:80]))

# Mock: Alles, was er als Meldung ausgibt, muss es woertlich in der Firmware geben.
mock = re.sub(r'"""[^"]*"""', "", lies(os.path.join(BASIS, "..", "tools", "mock_api.py")))
mock = re.sub(r'"\s*\n\s*"', "", mock)  # ueber Zeilen verteilte Texte
meldungen = set(re.findall(r'(?:_fehler\(\s*\d+,|ergebnis\(\s*(?:True|False),|return None,)\s*"([^"]+)"', mock))
if len(meldungen) < 40:
    fehler.append("zu wenige Meldungen im Mock gefunden (%d)" % len(meldungen))
for t in sorted(meldungen):
    form = re.sub(r"%d", "#", t)
    if not t.startswith("Mock:") and form not in literale and "%s" not in t and \
            re.sub(r"\d+", "#", t) not in {re.sub(r"\d+", "#", x) for x in literale}:
        fehler.append("Mock antwortet anders als die Firmware: %r" % t)

# Puffer: laengster Text je Weg gegen die Groesse im Quelltext.
def groesse(datei, muster):
    return int(re.search(muster, lies(os.path.join(BASIS, datei))).group(1))


def pruefe_laenge(datei, ruf, platz):
    text = re.sub(r'"\s*\n\s*"', "", ohne_kommentare(lies(os.path.join(BASIS, datei))))
    texte = re.findall(ruf + r'[^;"]*"([^"]+)"', text)
    if not texte:
        fehler.append("keine Meldungen gefunden in " + datei)
    for t in texte:
        if len(t) >= platz:
            fehler.append("Meldung passt nicht in ihren Puffer (%d von %d): %s" % (len(t), platz - 1, t))


pruefe_laenge("src/main.cpp", r"setLadeWarnung\(", groesse("src/slots/SlotApi.cpp", r"g_ladeWarnung\[(\d+)\]"))
kurz = groesse("include/slots/SlotRuntime.h", r"FEHLER_LEN = (\d+)")
pruefe_laenge("src/slots/SlotRuntime.cpp", r"setErr\(", kurz)
pruefe_laenge("include/value_extract.h", r"setErr\(", kurz)

for f in fehler:
    print("TEXTE: " + f)
if fehler:
    sys.exit(1)
print("Texte: %d in Englisch und Deutsch (Seiten %d, Skripte %d, Firmware %d)"
      % (len(DE), len(seite.texte), len(skript), len(firmware)))
