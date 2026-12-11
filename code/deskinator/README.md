# Deskinator firmware (Arduino)

Firmware for the EK210 Deskinator, a small autonomous desk-cleaning robot.

## What it does
- Waits for a hand wave over an IR sensor to start.
- Runs two drive motors and a blower for 120 seconds (`CLEAN_TIME`).
- Two ultrasonic sensors watch for a desk edge. On an edge it brakes, turns away from the edge side, moves forward, and turns back to realign.
- At the end of the cleaning time it stops, turns the blower off, and plays a completion alert (LED and buzzer).

## Hardware
Arduino-style board with an dual H-bridge motor driver, two trigger/echo ultrasonic distance sensors, an IR sensor on `A0`, a MOSFET-switched blower (PWM on pin 9), a buzzer, and an LED. Pin assignments are at the top of the sketch.

## How to run
Open `Deskinator_Final/Deskinator_Final.ino` in the Arduino IDE and upload. The sketch folder name must match the `.ino` name for the IDE to open it. Timing and speed constants (`TURN_TIME`, `MOTOR_SPEED`, `EDGE`) were tuned by hand on the physical robot.
