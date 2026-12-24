# HTTP API

[Deutsch](API.de.md)

Everything the web interface can do goes through these endpoints, it is a client like any other. **This
document is the authoritative description.** The OpenAPI file of the original project was dropped: it was
generated from source code comments that nobody maintained.

Base: `http://<device-ip>/`. HTTP only. Answers are JSON. Many field names are German, they are part of the
interface and stay as they are.

## One answer format

Every answer carries the same two fields:

| Field | Meaning |
|---|---|
| `ok` | `true` or `false`: did it work? |
| `message` | the same in words, in English since v0.6.0 |

The fields of the endpoint itself (`slots`, `rotation`, `ntp_server` …) come in addition. The HTTP status
says the same as `ok`, with **one** exception: finishing an update answers with 200 even if the image was
rejected, the rejection is in `ok`.

Up to v0.4.3 there were three formats side by side: `{status, message}` from the base firmware, `{ok, error}`
from this project and an English sentence in the field `status` for updates.

**For a transition period** the answers still carry the old fields: `status` (`"ok"`/`"error"`, for
intermediate states also `"rebooting"`, `"cancelling"`, `"gestartet"`, `"connected"`) and `error` in case of
an error. The reason: between installing the firmware and the file system, the old web interface runs on the
new firmware. **New code reads `ok` and `message`.**

The messages were German up to v0.5.7 and are English since v0.6.0, the web interface translates them itself.
Programs should therefore rely on `ok`, not on the wording.

`GET /api/v1/geraet` returns everything the overview shows about the device in one light call: `version`,
`freeHeap`, `heapFrag`, `uptimeSec`, `verbunden` (connected), `rssi`, `ssid`, `ip`, `zeitOk`, `zeitStatus`
(time), `zeitzone` (time zone), `rotation`, `werte`/`maxWerte` (values), `seiten`/`maxSeiten` (pages). It is
separate from `/api/v1/slots/status` on purpose: that one fetches the sources, this one does not.

Since v0.5.5 it also describes the **storage**: `resetGrund` (reason of the last start, tells a power-on from
a watchdog or low voltage), `flashEcht`/`flashKonfiguriert` (real and configured flash size, if they differ,
the flash layout does not match the hardware), `fsGesamt`/`fsBelegt` (file system total and used) and an
object `dateien` (files) with `slots`, `slotsSicherung`, `slotsDefekt`, `slotsTemp` and `config`. A number is
the file size, `null` means **does not exist**: "missing" and "empty" are two different findings.

`GET /api/v1/dateien` (since v0.5.6) tells what is really in the file system: `dateien[]` (name and size of
each file in the root directory), `ordner[]` (name, number and sum for each folder, **recursive over all
levels**), plus `anzahl` (number), `summe` (sum), `summeBloecke` (sum in blocks), `fsGesamt`, `fsBelegt`,
`blockGroesse` (block size) and `ueberhang` (excess).

`summe` is the raw bytes, `summeBloecke` the same files rounded up to whole blocks, which is how LittleFS
really stores them. `ueberhang` is `fsBelegt − summeBloecke`, **the part that rounding does not explain**:
mainly the metadata pairs of the folders. The value only becomes suspicious when it **grows** over time. The
device delivers the numbers, judging them is up to you.

`POST /api/v1/slots/restore` takes a complete backup (the same document that `GET /api/v1/slots` returns),
checks it, applies it and writes **once**. Before, a restore took up to 25 single calls that each wrote to the
flash, and between two of them the values were half removed and half created.

`GET` and `POST` `/api/v1/ntp/config` carry `ntp_server` and a `zeitzone` as POSIX rule
(`CET-1CEST,M3.5.0,M10.5.0/3`). It is optional: without the field your setting is kept, an empty value resets
it to Central Europe. The rule takes effect at once without a restart, and the night mode uses it.

`GET /api/v1/slots/status` returns an object `geraet` next to `slots[]` with the state of the device:
`version`, `freeHeap` (bytes), `heapFrag` (percent), `uptimeSec`, `rssi` (dBm). `version` is the reliable
source for the firmware version. The cache identifier of the web interface says nothing about it: since v0.5.0
it depends on the **content** of the file system (`"<identifier>-<file size>"`).

`POST /api/v1/ntp/sync` **only starts the synchronization** and answers at once with
`{"status": "gestartet"}`. The result is in `GET /api/v1/ntp/status` shortly afterwards (`lastOk`,
`lastStatus`, `lastSyncTime`). Up to v0.3.2 the call waited up to five seconds and the device stood still
meanwhile.

**Finishing an update** (`POST /api/v1/ota/fw` or `/ota/fs`): `status` is `ok` or `error`, the details are in
`message`. The HTTP status is 200 even for a rejected image, the rejection is in the field, not in the code.

**No CORS.** The interface is meant for the web interface on the same device (same-origin). There are no
permissions for other sites, `OPTIONS` is answered with 404 like any unknown path.

## Values and pages

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/v1/slots` | complete configuration: `slots[]`, `layout[]`, `teilung[]` (split), colors, brightness, night mode |
| `POST` | `/api/v1/slots` | create or change **one** value (`index` in the body) |
| `DELETE` | `/api/v1/slots/{index}` | delete a value |
| `POST` | `/api/v1/slots/test` | let the **device** fetch an address, returns status, part of the answer and the JSON fields found |
| `GET` | `/api/v1/slots/status` | current state of each value: value, age, outdated, warning/alarm, last error |
| `POST` | `/api/v1/slots/settings` | page settings: interval, layout, split, colors, brightness, night mode |

A value (excerpt):

```json
{
  "index": 0,
  "enabled": true,
  "url": "http://192.0.2.10:8082/rest-api/v1/state/example.0.value/plain",
  "field": "",
  "label": "Load",
  "unit": "%",
  "decimals": 0,
  "refreshSec": 30,
  "page": 1,
  "pos": 0,
  "wertSize": 6, "labelSize": 3, "unitSize": 3,
  "einheitDaneben": true,
  "color": 65535,
  "anzeige": 2, "barMin": 0, "barMax": 100,
  "warnAbove": 80, "alarmAbove": 95, "warnBelow": null, "alarmBelow": null
}
```

`wertSize` is the font size of the value, `einheitDaneben` puts the unit next to it, `anzeige` is the look
(0 = number, 1 = bar, 2 = both).

`label` (max. 23), `unit` (max. 15) and `field` (max. 31) are limited in **bytes** (UTF-8), umlauts and `°`
take two. `label` and `unit` appear on the display and may only contain characters of its font: ASCII and
`° ä ö ü Ä Ö Ü ß`. Everything else is rejected with `400`. `field` is never drawn, there only control
characters are forbidden.

The check is strict and **transactional**: if one field is rejected, nothing changes at all. A value outside
the allowed range is **rejected**, not silently adjusted. Otherwise you would get "saved" for something you
have never set.

## Device

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/v1/wifi/scan` · `/api/v1/wifi/status` | search for networks, state of the connection |
| `POST` | `/api/v1/wifi/connect` | enter the home network |
| `GET`/`POST` | `/api/v1/ntp/config` · `/api/v1/ntp/status` · `/api/v1/ntp/sync` | time |
| `GET`/`POST` | `/api/v1/display/rotation` | rotation of the screen, 0 to 7 |
| `GET`/`POST` | `/api/v1/display/language` | language of the messages on the display: `{"language": "en"}` or `"de"` (since v0.6.0) |
| `GET` | `/api/v1/logs` · `/api/v1/logs/download` | log, in English since v0.6.0 |
| `GET` | `/api/v1/dateien` | directory of the file system (diagnosis) |
| `POST` | `/api/v1/logs/clear` · `/api/v1/reboot` | clear the log, restart |
| `GET`/`POST` | `/api/v1/token/check` · `/api/v1/token/save` | check/set the password |

## Updates

| Method | Path | Purpose |
|---|---|---|
| `POST` | `/api/v1/ota/fw` | firmware image (multipart) |
| `POST` | `/api/v1/ota/fs` | file system image (multipart) |
| `GET` | `/api/v1/ota/status` | progress, errors |
| `POST` | `/api/v1/ota/cancel` | cancel a running update |

**The device checks the kind of image itself.** The path (`/fw` or `/fs`) comes from the client, the content
is checked in the first chunk: `0xE9` as first byte = firmware, the characters `littlefs` from byte 8 = file
system. If they do not match, the image is rejected **before** a byte is written to the flash, with a message
that says what was recognized and that nothing has been written. A client that is wrong cannot overwrite the
wrong area of the flash.

## Password protection

If a password is set, all `/api/v1/…` endpoints require the header `Authorization: Bearer <password>`,
otherwise they answer with `401`. Without a password everything is open.

## How the web interface is served

Static files are sent with `Cache-Control: no-cache` and an identifier
(`ETag: "<identifier>-<file size>"`, the identifier depends on the content of the file system).
`If-None-Match` is answered with a `304` without content. This is what makes an update arrive at all: before,
`max-age=86400` without an identifier applied, and after an update browsers mixed new HTML with old JavaScript.

A `304` carries **neither `Content-Type` nor `Content-Length`** on purpose. The browser would copy both into
its stored version and mark the file as empty or as the wrong type.
