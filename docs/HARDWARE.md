# Hardware and hard limits

[Deutsch](HARDWARE.de.md)

## The device

**GeekMagic SmallTV-Ultra**: a finished desk device with an ESP8266 (ESP-12F) and a 240×240 IPS
display (ST7789, hardware SPI), powered over USB-C. The firmware also runs on the related
**HelloCubic Lite** (same base, different case), but only the SmallTV-Ultra is tested here.

| | |
|---|---|
| Chip | ESP8266 (ESP-12F), 80 MHz, **no** second core, **no** floating point unit |
| Memory | about 80 KB usable, the limit that decides everything |
| Flash | 4 MB, layout `eagle.flash.4m2m.ld`: about 1 MB program, **2,072,576 bytes file system** (LittleFS) |
| Display | 240×240, ST7789, hardware SPI |
| Network | Wi-Fi 2.4 GHz, **HTTP only** |

## Hard limits

**No HTTPS.** BearSSL needs more memory than the chip has, and there is no trick that changes this.
Keep the device in your own network. Making it reachable from the internet goes against the express
advice of this documentation.

**No bootloader rollback.** Unlike the ESP32 there is no second partition that an update could be
written to and rolled back from. A broken image does not start. What protects you:

- The device checks the **kind** of an uploaded image itself (first 16 bytes: `0xE9` = firmware,
  `littlefs` from byte 8) and rejects the wrong one **before** it writes.
- If the file system is empty or unreadable, the firmware opens an emergency upload by itself
  (`/legacyupdate`). The web interface may be gone, the way back is not.
- The **rescue mode** of the base firmware detects repeated failed starts and boots into a reduced
  state that still accepts uploads. It must not be broken.

**No second core.** Fetching, drawing and the web server share one loop. That is why every fetch has a
time limit and the display only draws what has changed.

**No floating point unit.** `double` pulls several kilobytes of conversion code from the C library.
ArduinoJson therefore uses `float` (`-DARDUINOJSON_USE_DOUBLE=0`), and a post-build step removes
floating point output from `printf` (`scripts/strip_float_printf.py`).

## Flash layout

```
0x000000  program (about 1 MB)      <- smalltv-firmware.bin
0x200000  file system (2,072,576 B) <- smalltv-littlefs.bin, contains the web interface
0x3FA000  EEPROM / system area      <- Wi-Fi credentials and password survive here
```

Two consequences:

1. A **file system update overwrites `/slots.json`** with all values you have set up. Since firmware
   v0.3.0 the device writes them back by itself afterwards. On older firmware **back them up first**
   (update page).
2. **Wi-Fi credentials and password survive** every update because they are not stored in the file
   system.

## Limits of the display

- **4 pages with up to 4 values each, 12 values in total.** This is a limit of the display, not of
  the technology: the time you wait for a certain value is the number of pages × the interval.
- Text that is too wide or too high is **cut off at the edge of the tile**, never made smaller. If you
  choose a text size that is too large, you see it at once and pick a smaller one. The device does not
  work against your settings.
- The font has a grid of 6×8 pixels per size step, so size 10 means 60×80 pixels per character.
