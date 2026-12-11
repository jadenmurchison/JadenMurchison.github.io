// ========== ULTRASONIC SENSORS ==========
const int trigPinL = 6;
const int echoPinL = 7;
const int trigPinR = 2;
const int echoPinR = A3;
const float EDGE = 30;

// ========== IR SENSOR ==========
const int irPin = A0;
const int THRESHOLD = 500;
const int WAVE_TIME = 500;

// ========== OUTPUTS ==========
const int buzzerPin = A1;
const int ledPin    = A2;
const int blowerPin = 9;   // MOSFET gate — PWM capable

// ========== MOTOR 1 (RIGHT FRONT) ==========
const int M1_IN1 = 13;
const int M1_IN2 = 12;
const int M1_EN  = 10;

// ========== MOTOR 2 (LEFT FRONT) ==========
const int M2_IN1 = 4;
const int M2_IN2 = 8;
const int M2_EN  = 5;

// ========== TIMING ==========
const unsigned long CLEAN_TIME       = 120000;
const unsigned long TURN_TIME        = 2300;
const unsigned long FORWARD_12CM_TIME = 700;

// ========== SPEED ==========
const int MOTOR_SPEED  = 160;   // Reduced from 200 for better edge stopping
const int BLOWER_SPEED = 255;   // Full speed — adjust 0-255 if needed

// ========== STATE ==========
bool started  = false;
bool finished = false;
unsigned long cleaningStartTime = 0;

// ========================================
void setup() {
  Serial.begin(9600);

  // Ultrasonic
  pinMode(trigPinL, OUTPUT);
  pinMode(echoPinL, INPUT);
  pinMode(trigPinR, OUTPUT);
  pinMode(echoPinR, INPUT);

  // IR
  pinMode(irPin, INPUT);

  // Outputs
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin,    OUTPUT);
  pinMode(blowerPin, OUTPUT);

  // Motor 1
  pinMode(M1_IN1, OUTPUT);
  pinMode(M1_IN2, OUTPUT);
  pinMode(M1_EN,  OUTPUT);

  // Motor 2
  pinMode(M2_IN1, OUTPUT);
  pinMode(M2_IN2, OUTPUT);
  pinMode(M2_EN,  OUTPUT);

  // Safe initial state
  turnMotorsOff();
  blowerOff();
  digitalWrite(ledPin, LOW);
  noTone(buzzerPin);
}

// ========================================
void loop() {

  // Wait for hand wave to start
  if (!started && detectWave()) {
    Serial.println("WAVE DETECTED - START CLEANING");
    started = true;
    startCleaning();
  }

  if (started && !finished) {

    // Check if cleaning time is up
    if (millis() - cleaningStartTime >= CLEAN_TIME) {
      finishCleaning();
      return;
    }

    // Read both sensors
    float distL = getDistance(trigPinL, echoPinL);
    float distR = getDistance(trigPinR, echoPinR);

    Serial.print("L: "); Serial.print(distL);
    Serial.print("  R: "); Serial.println(distR);

    bool edgeL = (distL > EDGE && distL != 0);
    bool edgeR = (distR > EDGE && distR != 0);

    if (edgeL || edgeR) {

      if (edgeL && edgeR) Serial.println("EDGE: BOTH");
      else if (edgeL)     Serial.println("EDGE: LEFT");
      else                Serial.println("EDGE: RIGHT");

      // Stop with active brake to kill momentum
      brakeMotors();
      delay(300);

      // Turn AWAY from edge side (both = default turn left)
      if (edgeL && !edgeR) {
        turnRight();
      } else {
        turnLeft();
      }
      delay(TURN_TIME);

      brakeMotors();
      delay(200);

      // Move forward away from edge
      moveForward();
      delay(FORWARD_12CM_TIME);

      brakeMotors();
      delay(200);

      // Re-align by turning back opposite direction
      if (edgeL && !edgeR) {
        turnLeft();
      } else {
        turnRight();
      }
      delay(TURN_TIME);

      brakeMotors();
      delay(200);

      moveForward();

    } else {
      moveForward();
    }

    delay(100);
  }
}

// ========================================
//             DISTANCE
// ========================================
float getDistance(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  long duration = pulseIn(echo, HIGH, 20000);
  if (duration == 0) return 0;
  return duration * 0.034 / 2;
}

// ========================================
//             WAVE DETECTION
// ========================================
bool detectWave() {
  int value = analogRead(irPin);
  if (value > THRESHOLD) {
    delay(WAVE_TIME);
    int value2 = analogRead(irPin);
    if (value2 < THRESHOLD) return true;
  }
  return false;
}

// ========================================
//             CLEANING CONTROL
// ========================================
void startCleaning() {
  cleaningStartTime = millis();
  blowerOn();
  moveForward();
}

void finishCleaning() {
  brakeMotors();
  blowerOff();
  finished = true;
  playCompletionAlert();
}

// ========================================
//             BLOWER CONTROL
// ========================================
void blowerOn() {
  analogWrite(blowerPin, BLOWER_SPEED);
  Serial.println("BLOWER ON");
}

void blowerOff() {
  analogWrite(blowerPin, 0);
  Serial.println("BLOWER OFF");
}

// ========================================
//             MOTOR CONTROL
// ========================================

// Forward — both motors drive
void moveForward() {
  digitalWrite(M1_IN1, LOW);
  digitalWrite(M1_IN2, HIGH);
  analogWrite(M1_EN, MOTOR_SPEED);

  digitalWrite(M2_IN1, HIGH);
  digitalWrite(M2_IN2, LOW);
  analogWrite(M2_EN, MOTOR_SPEED);
}

// Active brake — brief reverse pulse to kill momentum
void brakeMotors() {
  digitalWrite(M1_IN1, HIGH);
  digitalWrite(M1_IN2, LOW);
  analogWrite(M1_EN, 180);

  digitalWrite(M2_IN1, LOW);
  digitalWrite(M2_IN2, HIGH);
  analogWrite(M2_EN, 180);

  delay(80);
  turnMotorsOff();
}

// Coast stop — just cut power
void turnMotorsOff() {
  digitalWrite(M1_IN1, LOW);
  digitalWrite(M1_IN2, LOW);
  analogWrite(M1_EN, 0);

  digitalWrite(M2_IN1, LOW);
  digitalWrite(M2_IN2, LOW);
  analogWrite(M2_EN, 0);
}

// Turn right — left motor drives, right stops
void turnRight() {
  digitalWrite(M1_IN1, LOW);
  digitalWrite(M1_IN2, LOW);
  analogWrite(M1_EN, 0);

  digitalWrite(M2_IN1, HIGH);
  digitalWrite(M2_IN2, LOW);
  analogWrite(M2_EN, MOTOR_SPEED);
}

// Turn left — right motor drives, left stops
void turnLeft() {
  digitalWrite(M1_IN1, LOW);
  digitalWrite(M1_IN2, HIGH);
  analogWrite(M1_EN, MOTOR_SPEED);

  digitalWrite(M2_IN1, LOW);
  digitalWrite(M2_IN2, LOW);
  analogWrite(M2_EN, 0);
}

// ========================================
//             COMPLETION ALERT
// ========================================
void playCompletionAlert() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(ledPin, HIGH);
    tone(buzzerPin, 1000);
    delay(300);
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    delay(300);
  }
}