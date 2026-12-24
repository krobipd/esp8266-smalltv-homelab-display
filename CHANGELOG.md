# Changelog

Always install the firmware first, then the file system. Since 0.3.0 your setup is kept when the file system is updated.

## 0.6.0

- The web interface is available in English and German. The language follows the browser and can be switched at the top
- The messages on the display are available in both languages, too. Devices that are already set up stay German, new ones start in English. You can change it on the page "Screen", which used to be called "Drehung"
- Error messages of the API and the log are now in English
- Warnings about a damaged or lost setup are shown in full, before they were cut off after 95 characters
- The guides for hardware, building, usage and the API are available in English and German
- Links to Ko-fi and PayPal at the bottom of the web interface
- The files in a release are now called `smalltv-firmware.bin` and `smalltv-littlefs.bin`
- API addresses and stored settings are unchanged. Install both files, the firmware first

## 0.5.7

- Fixed the storage diagnosis: `GET /api/v1/dateien` reported 334 KB of leftover data that did not exist
- Only the firmware has to be installed, the file system is unchanged since 0.5.4

## 0.5.6

- Your setup is stored twice, the second copy is written 15 seconds later. If the main file is missing or damaged, the copy takes over and the web interface says so
- A read error no longer erases the Wi-Fi credentials
- A device that has lost its setup reports the loss instead of looking like a new one
- New diagnosis: `GET /api/v1/dateien` lists the files, `/api/v1/geraet` also shows the reason of the last start and the storage usage
- Less wear on the flash memory at startup
- Only the firmware has to be installed, the file system is unchanged since 0.5.4

## 0.5.4

- The device box is on the overview page, grouped by network, firmware, time and display
- Larger text on all pages

## 0.5.3

- New device box with address, Wi-Fi, version, uptime, last clock sync, free memory and used values and pages

## 0.5.2

- All responses of the API now use the same format with `ok` and `message`

## 0.5.1

- Fixed the file system update, which 0.5.0 rejected with "Bad Size Given". If you run 0.5.0, install this firmware first, then the file system

## 0.5.0

Superseded, do not install: the file system cannot be updated with this version. Use 0.5.1, which is otherwise identical.

## 0.4.3

- Same content as 0.4.1, with the build checks fixed. Use this version instead of 0.4.1 and 0.4.2

## 0.4.2

Superseded, do not install. Use 0.4.3.

## 0.4.1

Superseded, do not install. Use 0.4.3, which has the same content.

- Extended tests, a complete device mock for development without hardware, and improvements to the web interface

## 0.4.0

- No more colour test picture at startup. The start screen shows the address for ten seconds
- The values page shows free memory, uptime and Wi-Fi signal
- Syncing the clock no longer stops the device for up to five seconds
- A rejected update is shown as rejected, no longer as finished
- Other websites can no longer access the API through your browser (CORS removed)
- Around 800 lines of unused code removed

## 0.3.2

- Updates are verified with a checksum, a firmware without one is rejected
- Degree sign, umlauts and ß are drawn correctly in labels and units, characters the display does not know are rejected when saving

## 0.3.1

- A clock sync only counts if the clock has really been set
- Rescue mode: the device no longer returns to it after an emergency update, and the image is checked first
- After turning the display, connecting to Wi-Fi or a rejected update, the values come back immediately
- "New value" no longer overwrites a disabled value, and backups with a smaller layout can be restored

## 0.3.0

- Fetching a value no longer freezes the display and the web interface for about two seconds
- If the Wi-Fi is not available at startup, the device keeps trying every 60 seconds instead of staying in its own network
- Your setup survives a file system update

## 0.2.7

First public release.

- Up to 12 values on 4 pages, each with its own address, field and interval
- Text sizes, warning and alarm thresholds, night mode, brightness controlled by a data point
- Updates in the browser, backup and restore, optional password
