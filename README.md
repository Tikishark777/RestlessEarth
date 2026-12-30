# Restless Earth

A live earthquake clock for an ESP32 with two round displays. **Test version 0.11.0.**

**[Install it from your browser](https://tikishark777.github.io/RestlessEarth/)** in Chrome or Edge on a computer.

> For interest only. This is **not** an earthquake or tsunami warning system. Reports arrive minutes after the shaking.

## Screens

| Screen | What it shows |
| --- | --- |
| Latest quake | Magnitude, place and time; distance, direction and depth on the left |
| World globe | The past 24 hours on a turning globe with plate edges |
| Near you | A local map of the past 30 days |
| 24-hour drum | A seismograph-style trace, drawn from the quake list, not a sensor |
| 24-hour dial | Time of day against strength |
| Strongest this week | The largest quake of the past seven days |
| Depth | The week's quakes from the surface to 700 km |
| Plate edges | Your nearest plate boundary |
| Wave replay | The latest quake's waves, with rough travel times |
| Activity | Quakes reported in the last 24 hours and the last seven days |
| Cross-section | A cutaway showing how deep the latest quake was |
| Weather | Now and the next three days, from [Open-Meteo](https://open-meteo.com). Fahrenheit with miles, Celsius with kilometers |

A new nearby quake, or one of magnitude 6.5 and up anywhere, takes over both screens for a minute. You set the nearby magnitude and distance.

## Themes

Night Station, Control Room, Magma, Ocean Floor, Minimal, Drum Paper and Living Sky. Drum Paper has no animation, because pale screens can blink.

Living Sky changes with the season (flipped south of the equator) and switches between day and night at your own sunrise and sunset. Seasons change on March 1, June 1, September 1 and December 1.

## Parts

- 30-pin ESP32 (ESP-WROOM-32) with a screw-terminal breakout board
- Two 1.28 inch 240x240 GC9A01 round displays, seven pin
- USB data cable

## Wiring

| Display pin | Left screen | Right screen |
| --- | --- | --- |
| VCC | 3V3 | 3V3 |
| GND | GND | GND |
| SCL | GPIO 18 | GPIO 18 |
| SDA | GPIO 23 | GPIO 23 |
| RST | GPIO 21 | GPIO 4 |
| DC | GPIO 17 | GPIO 2 |
| CS | GPIO 16 | GPIO 5 |

## Setting it up

1. Install from the web page above.
2. On your phone, join **RestlessEarth-Setup** with the password on the right screen.
3. Open `http://192.168.4.1/`, choose your 2.4 GHz network on the Wi-Fi tab.
4. Open the address the clock shows, set your location, pick a theme and screens, and press **Save**.

Forgotten a page password? Hold the BOOT button for five seconds. The sign-in name is `quake`.

## The case (optional)

The TikiShark clock case is my own design, [free on MakerWorld](https://makerworld.com/en/models/3955491-esp32-dual-display-desk-clock-swappable-faceplate). Its faceplates are interchangeable, so any of them works with this clock.

## Good to know

- Small quakes are recorded much more completely in the United States than in many other places.
- Wave travel times and the distance to a plate edge are approximate.

## More TikiShark clocks

See [github.com/Tikishark777](https://github.com/Tikishark777) for my clocks, with many more to come.

## Credits

Created by John Christensen ([@Tikishark777](https://github.com/Tikishark777)), [MIT license](LICENSE). The wiring layout follows [SkyOrb by GulfCoastMaker](https://github.com/GulfCoastMaker/SkyOrb). Data sources are listed in [THIRD_PARTY.md](THIRD_PARTY.md).
