# RASTICrane servo driver (ESP32-S3)

Servo control firmware for the RASTICrane robotic arm in ME416, running on an ESP32-S3 SuperMini. It uses the ESP32's LEDC hardware PWM directly, with no servo library.

## What it does
- Drives three servos (base 0-300 degrees, shoulder 0-180, elbow 0-180) on pins 11, 10 and 9.
- Each servo is commanded on its own over USB serial at 115200 baud: `B <deg>`, `S <deg>`, `E <deg>`. You can type these into the Arduino Serial Monitor (Newline line ending) to jog the arm by hand.
- `V <deg/s>` sets the slew speed (default 120), `X` makes all servos limp, `?` prints current and target angles, and `P` replies `PONG` as a link check.

## Safety built in
- No pulses at power-up: each servo stays limp until it gets its first command.
- Every command is clamped to that servo's `SAFE_MIN` and `SAFE_MAX`.
- After the first command, each servo moves toward its target at no more than the slew speed, so there are no jumps.

## How to run
Open `rasticrane_ledc/rasticrane_ledc.ino` in the Arduino IDE. Select the ESP32S3 Dev Module (or the SuperMini entry) and turn on Tools -> USB CDC On Boot. It works with ESP32 Arduino core 2.x and 3.x.

The 3D simulator on the project page is a separate self-contained file (`rasticrane-sim.html` in the repo root).
