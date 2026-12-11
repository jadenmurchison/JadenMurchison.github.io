// Horizontal test stand: solenoid valve + e-match sequence with HX711 load cell logging to SD
#include <SPI.h>   // for SD card
#include <SD.h>    // for SD card
#include "HX711.h" // load cell amplifier, will convert analog signal to digital

const int SOLENOID_PIN = 9;   // solenoid MOSFET Q1 gate (D9 in the schematic)
const int EMATCH_PIN   = 7;   // e-match MOSFET Q2 gate (D7 in the schematic)
const int BUTTON_PIN   = 4;   // button between D4 and GND (uses internal pull-up)
const int SD_CS_PIN    = 10;  // SD card chip select
const int HX_DOUT_PIN  = 2;   // HX711 data out
const int HX_SCK_PIN   = 3;   // HX711 clock

const unsigned long VALVE_OPEN_MS  = 5000; // how long the valve stays open
const unsigned long EMATCH_FIRE_MS = 2500; // how long the e-match is powered
const unsigned long DEBOUNCE_MS    = 50;   // button must be stable this long to count
const unsigned long FLUSH_MS       = 1000; // how often data is pushed to the card

const float LOAD_CALIBRATION = 1.0; // load cell callibration factor (might be a different number) 
HX711 scale;

// starts tracking durations
File dataFile;
bool solenoidActive = false;
bool ematchActive   = false;
unsigned long solenoidStartTime = 0;
unsigned long ematchStartTime   = 0;
unsigned long lastFlush = 0;

bool buttonStable  = false;  // debounced button state (true = pressed)
bool buttonReading = false;  // last raw reading
unsigned long buttonChangeTime = 0;

// start solenoid valve and ematch
void startSequence() {
  unsigned long now = millis(); // keep track of the current time

  digitalWrite(EMATCH_PIN, HIGH);
  ematchStartTime = now; // assign to value of time the ematch lights
  ematchActive = true; // activates ematch

  digitalWrite(SOLENOID_PIN, HIGH);
  solenoidStartTime = now; // assign to value of time the solenoid opens
  solenoidActive = true; // activates solenoid

  Serial.println(F("Sequence started"));
}

// update solenoid valve
void solenoidUpdate() {
  // check if the solenoid currently open and if enough time has passed by doing if:
  // (current time) - (time solenoid open) > = (time solenoid is supposed to stay open),
  // then the solenoid will turn off
  if (solenoidActive && (millis() - solenoidStartTime >= VALVE_OPEN_MS)) {
    digitalWrite(SOLENOID_PIN, LOW);
    solenoidActive = false;
    Serial.println(F("Valve closed"));
  }
}

// update fire E-match
void ematchUpdate() {
  if (ematchActive && (millis() - ematchStartTime >= EMATCH_FIRE_MS)) {
    digitalWrite(EMATCH_PIN, LOW);
    ematchActive = false;
    Serial.println(F("E-match off"));
  }
}

// detect button press
void buttonDetect() {
  bool reading = (digitalRead(BUTTON_PIN) == LOW); // LOW = pressed with INPUT_PULLUP

  if (reading != buttonReading) { // if the raw reading changed
    buttonReading = reading; // restart the debounce timer
    buttonChangeTime = millis();
  }

  if ((millis() - buttonChangeTime >= DEBOUNCE_MS) && (reading != buttonStable)) {
    buttonStable = reading;
    if (buttonStable && !solenoidActive && !ematchActive) { // new press, and idle
      startSequence();
    }
  }
}

// read the load cell and log one row only when a new sample is ready
void logLoadCell() {
  if (!scale.is_ready()) { //if the load cell is not ready to be read
    return; // write nothing
  }

  float force = scale.get_units(); //read load cell and return values

  dataFile.print(millis());
  dataFile.print(',');
  dataFile.print(force, 3);
  dataFile.print(',');
  dataFile.print(solenoidActive ? 1 : 0);
  dataFile.print(',');
  dataFile.println(ematchActive ? 1 : 0);

  if (millis() - lastFlush >= FLUSH_MS) {
    dataFile.flush(); // make sure data is on the card if power is lost
    lastFlush = millis();
  }
}

void setup() {
  // outputs low before anything else so nothing fires on boot
  digitalWrite(SOLENOID_PIN, LOW);
  digitalWrite(EMATCH_PIN, LOW);
  pinMode(SOLENOID_PIN, OUTPUT);
  pinMode(EMATCH_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Serial.begin(115200);

  // for SD card
  if (!SD.begin(SD_CS_PIN)) { // if sd card is not working
    Serial.println(F("SD init failed!")); //sd initialization failed
    while (true); // stops running bc no point running without storage
  }

  // write data to SD card
  dataFile = SD.open("THRUST.CSV", FILE_WRITE); //opens file on SDC
  if (!dataFile) {
    Serial.println(F("Could not open THRUST.CSV"));
    while (true);
  }
  dataFile.println(F("time_ms,force,solenoid,ematch")); // header (also marks the start of each run)
  dataFile.flush();

  // for load cell
  scale.begin(HX_DOUT_PIN, HX_SCK_PIN); // initialize with data output, clock input
  scale.set_scale(LOAD_CALIBRATION); // set the scale using calibration
  scale.tare(); // reset the scale to 0

  Serial.println(F("Ready"));
}

void loop() {
  buttonDetect();   // check for button press
  solenoidUpdate(); // checks if it's time to close
  ematchUpdate();   // checks if it's time to stop firing 
  logLoadCell();    // keep writing data
}
