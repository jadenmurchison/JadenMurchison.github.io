# BURPG test stand firmware (Arduino)

Firmware for the horizontal test stand in the BURPG Hybrid Intro Project: it fires the solenoid valve and e-match in sequence and logs load cell data to an SD card.

## What it does
- On a debounced button press, powers the e-match (2.5 s) and opens the solenoid valve (5 s) at the same time.
- Both outputs start low at boot, so nothing fires on power-up.
- Reads an HX711 load cell amplifier continuously and writes `time_ms,force,solenoid,ematch` rows to `THRUST.CSV` on the SD card, flushing once per second.
- Prints status to the serial monitor at 115200 baud.

## Hardware
Arduino-style board, HX711 and load cell, SD card module (chip select on pin 10), MOSFET drivers for the solenoid (pin 9) and e-match (pin 7), and a button on pin 4 with the internal pull-up.

## Notes
`LOAD_CALIBRATION` is a placeholder of 1.0 and must be calibrated against known weights before the force column is in real units. Requires the `HX711` library.

## How to run
Open `BURPG_Test_Stand/BURPG_Test_Stand.ino` in the Arduino IDE and upload. The sketch folder name must match the `.ino` name.
