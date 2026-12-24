<div align="center">

<img src="docs/img/icon.svg" width="160" alt="SmallTV Homelab Display icon">

# SmallTV Homelab Display

**Turns the GeekMagic SmallTV-Ultra into a homelab display: fetches its values itself, set up in the browser, no soldering**

**Release:** [![Release](https://img.shields.io/github/v/release/krobipd/esp8266-smalltv-homelab-display?sort=semver&label=Release&color=2ea44f)](https://github.com/krobipd/esp8266-smalltv-homelab-display/releases/latest) [![Downloads](https://img.shields.io/github/downloads/krobipd/esp8266-smalltv-homelab-display/smalltv-firmware.bin?label=Downloads&displayAssetName=false&color=2ea44f)](https://github.com/krobipd/esp8266-smalltv-homelab-display/releases)

**Build:** [![Build](https://github.com/krobipd/esp8266-smalltv-homelab-display/actions/workflows/build.yml/badge.svg)](https://github.com/krobipd/esp8266-smalltv-homelab-display/actions/workflows/build.yml) ![ESP8266](https://img.shields.io/badge/ESP8266-240%C3%97240-E7352C?logo=espressif&logoColor=white) ![PlatformIO](https://img.shields.io/badge/PlatformIO-6.1-FF7F00?logo=platformio&logoColor=white) [![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)

**Support:** [![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-ff5e5b?logo=ko-fi)](https://ko-fi.com/krobipd) [![PayPal](https://img.shields.io/badge/Donate-PayPal-blue.svg)](https://paypal.me/krobipd)

[Deutsche Beschreibung](README.de.md)

</div>

---

Custom firmware for the **GeekMagic SmallTV-Ultra** (ESP8266, 240×240). The display fetches its values over HTTP, from
ioBroker, your own API or any address that returns text or JSON, and draws them itself. Everything is set up in a web
interface on the device. No server that pushes data, no MQTT, no cloud.

![Values page](docs/img/values.png)

## Features

- **Up to 12 values on 4 pages** that change automatically, with one, two or four values per page.
- **Every value has its own address, field and interval.** Plain text is used as it is, from JSON it takes the field you
  name.
- **Your own look for each value:** number, bar or both, separate text sizes for value, label and unit, any colour.
- **Warning and alarm thresholds**, above and below. An alarm brings its page to the front.
- **Outdated instead of wrong.** If a source stops answering, the value is marked as outdated and shows its age.
- **Brightness** fixed, controlled by a data point or with a night mode.
- **Updates in the browser.** The device checks every image itself before it writes anything.
- **Your setup is safe.** It is stored twice, survives updates and can be saved as a file.
- **Optional password.** Open by default, an empty password turns it off again.
- **English and German**, for the web interface and for the messages on the display.

## Requirements

- A GeekMagic SmallTV-Ultra with its original firmware. It does not have to be opened
- Wi-Fi with 2.4 GHz
- A source that answers a plain HTTP request with a value

| | |
|---|---|
| **Sources** | ioBroker (REST API of the web adapter), any address that returns text or JSON |
| **Little tested** | HelloCubic Lite, which has the same hardware base |
| **Not supported** | HTTPS, the chip does not have enough memory for it. Keep the device in your own network |

## Installation

1. Download both files from the [latest release](https://github.com/krobipd/esp8266-smalltv-homelab-display/releases/latest):
   `smalltv-firmware.bin` and `smalltv-littlefs.bin`.
2. Open the update page of the original firmware and install the **firmware first**, then the **file system**. Without the
   second file there is no web interface. Pitfalls and the way back: [BUILD.md](docs/BUILD.md).
3. Connect to the Wi-Fi network `GeekMagic` (password `smalltv123`), open `http://192.168.4.1` and enter your own Wi-Fi.
4. Open the page **Values**, choose **New value**, enter the address and test it. The test runs on the
   device, so you know that it reaches the source: [USAGE.md](docs/USAGE.md).

Do not cut the power while an update is being written. This chip has no way back to the previous firmware.

## Data sources

| Source | Address |
|---|---|
| **ioBroker**, plain value | `http://<host>:8082/rest-api/v1/state/<object-id>/plain` |
| **ioBroker**, JSON | `http://<host>:8082/rest-api/v1/state/<object-id>`, field `val` |
| **Your own service** | any address that returns text or JSON |

## Documentation

| | |
|---|---|
| [HARDWARE.md](docs/HARDWARE.md) | device, chip, memory layout, limits |
| [BUILD.md](docs/BUILD.md) | building, testing, installing |
| [USAGE.md](docs/USAGE.md) | language, first start, values, pages, thresholds, backup, rescue mode |
| [API.md](docs/API.md) | HTTP and JSON interface |

## Building

Needs PlatformIO 6.1.19.

```sh
cd firmware && pio run && pio run -t buildfs   # firmware and file system
cd .. && tools/paket.sh                        # packs both into dist/<version>/ with checksums
tools/run_tests.sh                             # all tests, no device needed
python3 tools/mock_api.py                      # web interface without a device: http://127.0.0.1:8099/
```

| Path | Content |
|---|---|
| `firmware/src`, `firmware/include` | firmware, the logic is in the headers and can be tested without a device |
| `firmware/data/web` | web interface |
| `firmware/UPSTREAM.md` | what comes from the original project and what is new |
| `tests` | tests of the logic, the web interface and the tools |
| `tools` | build, test and packaging scripts, device mock |

Code comments are in German.

## Changelog

All changes are listed in [CHANGELOG.md](CHANGELOG.md).

## Support Development

SmallTV Homelab Display is free and open source. If you find it useful, consider buying me a coffee:

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-ff5e5b?style=for-the-badge&logo=ko-fi)](https://ko-fi.com/krobipd)
[![PayPal](https://img.shields.io/badge/Donate-PayPal-blue.svg?style=for-the-badge)](https://paypal.me/krobipd)

## License

[GPL-3.0-or-later](LICENSE). This firmware is a fork of
[Times-Z/GeekMagic-Open-Firmware](https://github.com/Times-Z/GeekMagic-Open-Firmware) (GPL-3), which provides the device
access, the base of the web server, the rescue mode and the Wi-Fi and time functions. That project builds on the work of
[GeekMagicClock](https://github.com/GeekMagicClock/smalltv-ultra). Use at your own risk, without warranty. This is an
independent project and not affiliated with GeekMagic.
