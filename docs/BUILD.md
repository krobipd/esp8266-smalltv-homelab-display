# Building, testing, installing

[Deutsch](BUILD.de.md)

## Requirements

- **PlatformIO** (`pip install platformio`), it downloads the toolchain and the ESP8266 core itself
- `c++` (C++17), `node` and `python3` for the tests, which need no device
- **no** soldering and **no** serial connection, everything runs in the browser

## Building

```sh
cd firmware
pio run                 # firmware    -> .pio/build/esp12e/firmware.bin
pio run -t buildfs      # file system -> .pio/build/esp12e/littlefs.bin
```

The version comes from **`firmware/VERSION`** (not from git). `scripts/git_version.py` turns it into
`include/project_version.h` before every build. The cache identifier of the files served by the device
depends on the content of the file system instead: every changed web interface gets a new one when it is
built.

## Making a package

```sh
tools/paket.sh          # -> dist/<VERSION>/ with both images and SHA256SUMS.txt
```

The CI runs the same step. The tests check the image detection against **exactly these** files, not
against made-up header bytes.

## Testing (without a device)

```sh
tools/run_tests.sh
```

The main steps:

| Step | What it checks |
|---|---|
| **host tests** (`tests/host/*.cpp`) | the logic: configuration codec, value extraction, thresholds, time arithmetic, tile geometry, cache identifiers, image detection |
| **`check_web.sh`** | syntax of every JS file and of the mock. One wrong quotation mark can disable a whole page without any build noticing |
| **`check_texte.py`** | every text of the web interface has a German version, the mock answers word for word like the firmware |
| **`test_slots_payload.mjs`** | what the values page really sends |
| **`test_ota_erkennung.mjs`** | firmware/file system detection against the real images from `dist/` |
| **`test_sicherung.mjs`** | backup and restore against the mock |
| **`test_cache.mjs`** | cache headers and `304` answers |
| **`test_ota_ablehnung.mjs`** | that the device rejects an image sent to the wrong place |

To see and use the web interface without hardware:

```sh
python3 tools/mock_api.py     # http://127.0.0.1:8099/
```

The mock reproduces **all** endpoints and answer formats of the firmware, including the rejections. If
you change an endpoint in the firmware, change the mock as well: a mock that demands less than the device
hides exactly the errors it is there for.

## Installing

**There are always two files.** `smalltv-firmware.bin` is the program, `smalltv-littlefs.bin` the web
interface. Without the second one there is no web interface.

### First installation (original firmware)

1. Connect to the Wi-Fi of the device and open the update page of the original firmware
   (`http://192.168.4.1/update` or `/legacyupdate`).
2. Upload the **firmware** (`smalltv-firmware.bin`) → restart.
3. Upload the **file system** (`smalltv-littlefs.bin`) → restart.
4. `http://192.168.4.1` → page **Wi-Fi** → enter your home network.

### Updating a running installation

Use the page **Update** on the device. It recognizes by itself which kind of image you have chosen and
shows it ("Recognized: Firmware" / "Recognized: Web interface (file system)"). The device checks it again
on its own and rejects the wrong kind before it writes.

Since v0.3.2 the device also requires the MD5 checksum for a **firmware** image (header `X-Abbild-MD5`)
and only activates an image whose checksum matches. The updater itself only checks the first byte, and an
incomplete program would be a brick without rollback. The update page calculates the checksum by itself.
Without a browser (`MD5SUMS.txt` is part of the release):

```sh
curl -F "file=@smalltv-firmware.bin" \
     -H "X-Abbild-MD5: $(grep firmware MD5SUMS.txt | cut -d' ' -f1)" \
     http://<device>/api/v1/ota/fw
```

> ⚠️ **Firmware first, then the file system.** Since firmware v0.3.0 the device writes its settings back
> into the new file system after a file system update. With older firmware the file system update deletes
> `/slots.json`, so download a backup first (update page). Wi-Fi credentials and password are always kept,
> they are stored in the EEPROM.

> ⚠️ **Do not cut the power while an update is being written.** There is no bootloader rollback.

### If the web interface is gone

If the device starts but does not find a usable file system, the firmware opens `/legacyupdate`, where you
can upload the file system again. If the device stays completely silent, the rescue mode of the base
firmware takes over after several failed starts.

## Checking after an update

```sh
python3 tools/abnahme.py <device-address> --messen --zeit --drehung --werte
```

This checks through the API what can be checked without touching the device: response times (no gap over
500 ms), time synchronization with a wrong and a correct server, rotation there and back, the values you
have set up. `--speichern state.json` before a file system update and `--vorher state.json` afterwards
prove that nothing was lost. `--wlan` (from v0.3.0) and `--ota <firmware.bin>` (from v0.3.2) depend on the
version, the script refuses them otherwise. If password protection is on, add `--passwort`.

## Common pitfalls

| Symptom | Cause | Solution |
|---|---|---|
| "Not Enough Space" at about 79 % | The file system image was sent to the firmware endpoint | Use the current update page (clear the browser cache). Newer firmware rejects this at once with a clear message |
| The page only shows an upload form | `smalltv-littlefs.bin` is missing | Install the file system image |
| The web interface behaves strangely after an update | The browser keeps old files | Clear the cache or use a private window. From v0.2.3 the firmware prevents this |
| `192.168.4.1` cannot be reached | The computer is still in the home network | Change the Wi-Fi, the address is not part of the home network |
| No `GeekMagic` network in sight | The device is already in the home network | Read the address from the display: it is shown for 10 s after the start, and permanently on the empty page as long as no value is set up |
