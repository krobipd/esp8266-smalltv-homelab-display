# Usage

[Deutsch](USAGE.de.md)

Everything is done in the web interface of the device. It does not need an account.

## Language

The web interface is available in English and German. It follows the language of your browser. The button
**DE/EN** at the top next to the title switches it, and the browser remembers your choice.

The messages on the **display** itself have their own setting: page **Screen** → *Language on the display*.
New devices start in English, devices set up before v0.6.0 stay German. The log is always in English.

## First start

After the installation the device is **not** in your home network, it opens its own Wi-Fi.

1. Wi-Fi list on your phone or laptop → **`GeekMagic`** → password **`smalltv123`** ("no internet" is
   normal).
2. Open `http://192.168.4.1` → page **Wi-Fi** → choose your home network and enter the password.
3. The device connects and shows its address. From then on you reach it at this address in your home
   network.

The device only opens its own Wi-Fi while no known network can be reached. It is the way back if something
changes in your home network.

## Setting up a value

Page **Values** → *New value*. The assistant has five steps:

**1. Address.** The URL that returns the value. Only `http://`.

```
ioBroker, plain value:  http://<host>:8082/rest-api/v1/state/<object-id>/plain
ioBroker, as JSON:      http://<host>:8082/rest-api/v1/state/<object-id>
```

Then press **Test**. The **device** fetches the address, not the browser. Only this proves that the display
reaches the source: a test from the browser would look fine even if the device had no access. The test
shows the answer and, for JSON, the fields it has found.

**2. Field.** Leave it empty for `/plain`, the whole answer is the value. For JSON enter the name of the
field (`val` for the ioBroker REST API). Nested fields are not supported.

**3. Label and unit.** The label may stay empty, a single obvious value needs no heading. The unit holds 15
characters and is often used for a small addition (`% (week)`). Both may contain umlauts, ß and the degree
sign (`°C`): these are the characters the display knows in addition to letters, digits and punctuation.
Everything else is rejected when you save instead of ending up as a wrong character on the display. The
limits (label 23, unit 15) count bytes: umlauts and `°` take two.

**4. Look.**

| Setting | Effect |
|---|---|
| Shown as | number only · bar only · bar with number |
| Start / end of the bar | scale of the bar |
| Font size of value / label / unit | 1 to 10 each, **independent of each other** |
| Unit next to the value | on: `42 %` in one line · off: the unit in its own line below |
| Color | normal color of the value |

The preview next to it is as large as the display and calculates 1:1. What fits there also fits on the
device.

**5. Thresholds.** Warning and alarm, each above and below. Empty means no limit. An alarm colors the value
and **brings its page to the front**, so you see it without waiting for the page change.

## Pages and change

Page **Values** → *Pages & change*:

- **Interval**: how long a page stays (0 = no change).
- **Layout per page**: 1 large value · 2 values on top of each other · 4 values.
- **Height of the two halves** (only for "2 values on top of each other"):
  - *automatic* (default): the page is divided in proportion to the height of the content, which only
    depends on the **font sizes** you have set and not on the measured value. The layout does not jump when
    9 % becomes 100 %.
  - *fixed*: 30/40/50/60/70 %. No half gets smaller than 20 %.
- **Warning and alarm color** apply to all values.

A value has a page and a place. If you make a page smaller (for example from 4 to 2 values), the device
rejects the change as long as a value uses a place that would no longer exist. It does not move the value
silently.

## Brightness and night

Page **Values** → *Pages & change*:

- **Fixed value** (0 to 100 %), or
- **switched by a data point**: a URL that returns "on" or "off" (number, `true`, `on`, …), with its own
  interval and one brightness each for on and off. The display can follow the light in the room, for
  example.
- **Night mode**: its own brightness from hour X to hour Y. 0 turns the display off.

## When a value is outdated

If a fetch fails, the device keeps the last good value, marks it as **outdated** and shows its age ("5min
ago"). A bar without a reliable value stays empty and the number becomes a dash: a failed fetch must never
look like a measurement.

After several failed attempts the device asks less often, so that a dead source does not slow down
everything else.

## What the device tells you about itself

The start page **Overview** has a box **Device**, grouped by topic:

| | |
|---|---|
| **Network** | address, Wi-Fi name and signal strength |
| **Firmware** | version, time since the last start, free memory |
| **Time** | when the clock was last set (in the time zone of the device) and which zone applies |
| **Display** | values and pages in use, rotation |

If a piece of information is missing, its line is left out. The box refreshes every 30 seconds and does not
fetch any of your sources for this.

## Time and time zone

The page **Time** holds the time server and the time zone. The time zone is a POSIX rule. The common ones
are in a list, and you can enter your own (`CET-1CEST,M3.5.0,M10.5.0/3` is Central Europe with daylight
saving time). The night mode uses this rule: if it is wrong, the display gets dark at the wrong hour.

## Backup and restore

Page **Update**: *Download backup* saves all settings as a file, *Restore backup* writes them back. Since
firmware v0.3.0 the settings survive a file system update by themselves, the firmware writes them back into
the new file system. With older firmware, **make a backup before the file system update**. Wi-Fi credentials
and password are always kept.

## Password protection

Page **Password**. The web interface is **open** by default. In your own network that is your decision, not
an oversight. A password turns the protection on, an empty password turns it off again.

**Forgotten password: rescue mode.** Unplug the device three times in a row, each time within the first 20
seconds after switching it on. On the fourth start the display shows "RESCUE MODE" and opens the Wi-Fi
`GeekMagic` (password `smalltv123`). The rescue mode has no web interface, only an API:

```sh
curl -X POST http://192.168.4.1/api/v1/rescue/token -H 'Content-Type: application/json' -d '{"token":""}'
curl -X POST http://192.168.4.1/api/v1/rescue/reboot
```

The first command turns the protection off, the second one restarts normally.

## Other pages

| Page | Content |
|---|---|
| **Wi-Fi** | search for networks, connect, status |
| **Time** | time server, time zone, last synchronization |
| **Screen** | rotation (0 to 7) and language on the display |
| **Log** | messages of the device, also as a file |
| **Update** | install firmware and web interface, backup and restore, restart |
