# Epever Dual Battery Solar Charge Controller to Serial - Arduino

Reads an EPEVER / EPsolar **EPIPDB-COM** dual battery solar charge controller through its RJ45 port and prints the readings to the USB serial port once a second. It is a small Arduino-framework program for an ESP32-S3, built with PlatformIO.

```text
Batt1 12.87 V  Batt2 0.00 V  Panel 1.30 V  0.00 A  0.0 W  Temp 14 C  Type Sealed  Split 50/50
```

| Reading | Meaning |
|---|---|
| Batt1, Batt2 | Battery voltages (0.00 if no battery is connected) |
| Panel | Solar panel voltage, current, and power (voltage x current) |
| Temp | Temperature reported by the controller, in Celsius |
| Type | Battery type set on the controller: 1 Sealed, 2 Gel, 3 Flooded |
| Split | Share of the charge going to battery 1 / battery 2, in percent |

If the controller does not answer, it prints `No data from controller (N bytes received)`. This also appears once at start-up, before the first reading arrives.

## Hardware

- EPEVER EPIPDB-COM charge controller (10 A or 20 A)
- ESP32-S3 board (written for an ESP32-S3 SuperMini)
- 3.3 V to 5 V bidirectional logic level shifter
- RJ45 cable or breakout

## Wiring

The RJ45 port is **5 V serial at 9600 baud. It is not RS485 or Modbus**, and the ESP32 is a 3.3 V device, so use the level shifter on both data lines.

| Controller RJ45 | T568B wire color | Level shifter | ESP32-S3 |
|---|---|---|---|
| Pin 5 (controller TX) | White/blue | HV1 / LV1 | GPIO4 (RX) |
| Pin 6 (controller RX) | Green | HV2 / LV2 | GPIO5 (TX) |
| Pin 7 or 8 (ground) | White/brown or brown | GND | GND |
| | | LV | 3.3 V |
| | | HV | 5 V |

**Pins 1 and 3 carried about 11 V on the controller this was written for. Leave pins 1 to 4 unconnected.**

### Finding pin 1

These are the standard RJ45 pin numbers, as used in the EPIPDB library's pinout:

- **Socket:** look into it with the clip notch at the bottom. Pin 1 is on the left.
- **Plug:** hold it with the clip facing away from you and the cable pointing down. Pin 1 is on the left.

It is easy to count from the wrong end, which puts battery voltage where you expect a data line. **Check with a multimeter before connecting anything:** pins 7 and 8 should have continuity to the controller's ground, and pin 1 should read about 1 V below battery voltage. The wire colors only apply to a cable wired to T568B at both ends.

To use other GPIO pins, change `RX_PIN` and `TX_PIN` at the top of `src/main.cpp`.

## Build and run

1. Install [PlatformIO](https://platformio.org/).
2. Open this folder and upload it to the board, or run `pio run -t upload`.
3. Open the serial monitor at **115200 baud**, or run `pio device monitor`.

## Troubleshooting

- **0 bytes received:** check the ground, the level shifter's power, and that TX and RX are not swapped.
- **Bytes received but no readings:** the signal is garbled. Check the level shifter and connections.

## How it works

Once a second the program sends the two-byte request `AA 55`. The controller replies with a 46-byte message starting with `EB 90 EB 90 EB 90`. The EPIPDB library checks the message's CRC and decodes it.

| File | Purpose |
|---|---|
| `src/main.cpp` | Requests and prints the readings |
| `lib/EPIPDB` | Protocol library (modified, see below) |
| `platformio.ini` | Board and build settings |

## Credits and license

This project is released under the [MIT license](LICENSE), Copyright 2026 LaZorraTech. The included EPIPDB library has its own copyright and MIT license:

The controller protocol is handled by the [EPIPDB library](https://github.com/crathje/EPIPDB) by **Claas Anders Rathje**, Copyright 2019, used under the MIT license. Its license is in [lib/EPIPDB/LICENSE](lib/EPIPDB/LICENSE) and at the top of its source files.

Changes made to the copy here:

- One stray byte on the serial line could make the library miss the start of every message from then on. It now finds the next message.
- The battery type numbers in the comments now match the EPIPDB-COM manual (1 Sealed, 2 Gel, 3 Flooded).

This project is not affiliated with or endorsed by EPEVER.
