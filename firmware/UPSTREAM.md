<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Where this firmware comes from

This firmware is a fork of
[Times-Z/GeekMagic-Open-Firmware](https://github.com/Times-Z/GeekMagic-Open-Firmware) (as of v1.5.0,
GPL-3.0). This also decides the license: it **cannot be chosen**, the copyleft of the base continues to
apply. The license text is in [`../LICENSE`](../LICENSE), new files carry
`// SPDX-License-Identifier: GPL-3.0-or-later`.

## What was taken over

| Area | State |
|---|---|
| Device access (display through Arduino_GFX, backlight, SPI) | taken over, constants moved to `include/hardware/Pins.h` |
| Web server base (`Webserver`, static files) | taken over, extended by ETag and cache rules |
| Rescue mode (start counter, emergency update) | taken over, hardened (counter reset, image check, return values) |
| Wi-Fi and time synchronization | taken over, extended by the way back to the access point and a real success message |
| Password protection | taken over, but made **optional**, the device is open by default |
| Encrypted storage (`SecureStorage`) | taken over, a read error no longer overwrites the stored data |

## What this project adds

The actual purpose: fetching values over HTTP from the home network, converting them and showing them as
tiles (`slots/`, `config_codec.h`, `smalltv_util.h`, `value_extract.h`), the web interface for it in English
and German, the tests that need no device and the mock that replaces the whole device.

## What was removed

Image and GIF display, weather and stock displays, the RGB test picture at startup and the development
environment of the original project (devcontainer, VS Code settings, git hooks, Docker build script). The
OpenAPI description and its generator are gone as well: they were generated from comments that nobody
maintained. [`docs/API.md`](../docs/API.md) is the authoritative description of the interface.
