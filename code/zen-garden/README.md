# Robotic Zen Garden firmware (ESP32-S3)

The firmware for the ME416 Robotic Zen Garden, running on an ESP32-S3 SuperMini. It is version 5.4.0 and does everything on the board: it drives both steppers, plans the drawings, runs the lights and LCD, listens to the room, and serves the control app over Wi-Fi.

## What it does
- **Motion.** Drives two stepper drivers (step/direction on GPIO 4/5 and 6/7) with a synchronized step controller driven from a hardware timer, at 1/16 microstepping (3,200 microsteps per revolution). Motion has acceleration and braking, and speed is capped at 8 RPM (5 RPM for the complex patterns).
- **Kinematics.** Two-link arm geometry (two 3 in links) with forward and inverse kinematics, a drawing radius of 20 to 130 mm, and checks that reject any path outside the modeled workspace.
- **Eight drawing patterns.** Spiral, rings, rose, spirograph, Lissajous, star, square spiral and ripple. Size, detail and rotation can be set from the app.
- **Saved position.** The arm position, home and test approvals are stored in flash, so it can pick up where it left off after a power cycle. A saved position is marked invalid while a move is running, so an interrupted move forces a physical check.
- **Ambient mode.** An INMP441 microphone (GPIO 11/12/13) estimates the room's sound level. Three levels (Still, Social, Alive) change the drawing speed by up to 10% and the light color and brightness. A level only changes after the sound has stayed there for several seconds, to avoid flicker. Audio is never recorded or stored.
- **Lighting.** RGBW LED strip on GPIO 8 with solid, rainbow, breathe, follow-the-ball and off modes, plus the automatic ambient lighting. Brightness is capped in code.
- **LCD.** 16x2 I2C display (0x27 on GPIO 9/10) showing status, pattern progress and the room level.
- **Control.** A JSON HTTP API (`/api/draw`, `/api/home`, `/api/pause`, `/api/resume`, `/api/stop`, `/api/led`, `/api/ambient`, `/api/status`) used by the web control app. The board also serves a local control page at its own IP address for setup, motion verification and diagnostics. Serial commands: `STOP`, `PAUSE`, `RESUME`, `POSITION`, `HOME`, `PATTERNS`, `MIC`, `AMBIENT ON`, `AMBIENT OFF`.

## Safety built in
- Drawing is blocked until the circle, radial and spiral motion tests have each been run and approved by hand.
- If Wi-Fi drops, or the website stops polling, remote motion stops.
- Reference, jog and test commands only work from the local page, not from the website.

## Before you run it
1. Open `Zen_Garden_Master/Zen_Garden_Master.ino` in the Arduino IDE. It needs the ESP32 Arduino core 3.x and these libraries: ArduinoJson (version 7), LiquidCrystal_I2C and Adafruit NeoPixel.
2. **Wi-Fi details are removed from this public copy.** Set `WIFI_SSID` and `WIFI_PASSWORD` near the top of the file to your own network.
3. `GITHUB_ORIGIN` is the address of the website allowed to control the board. Change it if you host the control app somewhere else.

The control app itself is a separate website and is linked from the project page.
