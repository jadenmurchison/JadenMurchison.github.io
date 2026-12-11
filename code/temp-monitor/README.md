# Room Temperature Monitor firmware (Arduino)

Firmware for the EK131 room temperature monitor.

## What it does
- Reads a TMP36 sensor on `A0`, converts the ADC reading to volts and then to degrees C and F.
- Shows both temperatures on a 16x2 I2C LCD and prints them to the serial monitor once per second.
- If the temperature is at or below 80 F or at or above 90 F, it turns on a red LED and sounds a buzzer. Otherwise the alarm is off.

## Hardware
Arduino-style board, TMP36, 16x2 I2C LCD at address `0x27` (SDA on `A4`, SCL on `A5`), a red LED on pin 6, and a buzzer on pin 7. Requires the `LiquidCrystal_I2C` library.

## How to run
Open `Room_Temperature_Monitor/Room_Temperature_Monitor.ino` in the Arduino IDE and upload. The sketch folder name must match the `.ino` name.
