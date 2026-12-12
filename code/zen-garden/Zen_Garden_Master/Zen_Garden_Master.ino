
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include <ESP_I2S.h>
#include <esp_timer.h>
#include <atomic>
#include <math.h>
#include <ctype.h>

// =====================================================
// STILL ROBOTIC ZEN GARDEN
// FIRMWARE VERSION 5.4.0
//
// ALL EIGHT DRAWING PATTERNS
// INMP441 AMBIENT SOUND DETECTION
// THREE-LEVEL ADAPTIVE SPEED AND LIGHTING
// PERSISTENT POSITION AND HOME
// SYNCHRONIZED DDA MOTOR CONTROLLER
// LOCAL + GITHUB WEBSITE CONTROL
// =====================================================

// =====================================================
// WIFI CONFIGURATION
// =====================================================

const char* WIFI_SSID = "YOUR_WIFI_NAME";   // set to your own network
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const char* GITHUB_ORIGIN =
  "https://saps4808.github.io";

WebServer server(80);

bool wifiConnected = false;
bool serverStarted = false;
bool websiteActive = false;

String currentIP = "";

uint32_t lastWebsiteSeen = 0;
uint32_t lastReconnect = 0;

constexpr uint32_t WEBSITE_TIMEOUT = 30000;
constexpr uint32_t RECONNECT_INTERVAL = 15000;

// =====================================================
// MOTOR HARDWARE
// =====================================================

constexpr int S1 = 4;
constexpr int D1 = 5;

constexpr int S2 = 6;
constexpr int D2 = 7;

constexpr int FULL_STEPS = 200;
constexpr int MICROSTEPS = 16;

constexpr int STEPS_PER_REV =
  FULL_STEPS * MICROSTEPS;

constexpr int TIMER_US = 100;
constexpr int STEP_WIDTH_US = 10;
constexpr int DIR_SETUP_US = 10;

constexpr float MIN_RPM = 2.0f;
constexpr float MAX_RPM = 8.0f;

constexpr float DEFAULT_DRAW_RPM = 5.0f;
constexpr float APPROACH_RPM = 3.0f;
constexpr float TEST_RPM = 3.0f;

constexpr float COMPLEX_PATTERN_MAX_RPM = 5.0f;

constexpr float ACCEL = 100.0f;

constexpr int SIGN1 = 1;
constexpr int SIGN2 = 1;

// =====================================================
// BELT TRANSMISSION
// =====================================================

constexpr float M1_DRIVING_TEETH = 20.0f;
constexpr float M1_DRIVEN_TEETH = 20.0f;

constexpr float M2_DRIVING_TEETH = 20.0f;
constexpr float M2_DRIVEN_TEETH = 20.0f;

constexpr float RATIO1 =
  M1_DRIVEN_TEETH / M1_DRIVING_TEETH;

constexpr float RATIO2 =
  M2_DRIVEN_TEETH / M2_DRIVING_TEETH;

constexpr float ELBOW_SIGN = 1.0f;

constexpr float A = RATIO1;
constexpr float B = 0.0f;

constexpr float C = RATIO2;
constexpr float D = RATIO2 * ELBOW_SIGN;

// =====================================================
// ROBOT GEOMETRY
// =====================================================

constexpr float L1 = 76.2f;
constexpr float L2 = 76.2f;

constexpr float CENTER_X = 0.0f;
constexpr float CENTER_Y = 0.0f;

constexpr float CONTAINER_RADIUS = 148.0f;

constexpr float MIN_RADIUS = 20.0f;
constexpr float MAX_RADIUS = 130.0f;

constexpr float PI_F =
  3.14159265358979323846f;

constexpr float TAU_F = 2.0f * PI_F;

constexpr float Q1_MIN = -36000.0f;
constexpr float Q1_MAX = 36000.0f;

constexpr float Q2_MIN = 37.0f;
constexpr float Q2_MAX = 180.0f;

constexpr float CARTESIAN_INCREMENT = 1.0f;
constexpr float JOINT_INCREMENT = 1.0f;

constexpr int SAMPLES_PER_REV = 360;

// =====================================================
// PERSISTENT POSITION STORAGE
// =====================================================

Preferences preferences;

bool storageReady = false;
bool positionKnown = false;

bool circleApproved = false;
bool radialApproved = false;
bool spiralApproved = false;

// Preserve the existing v5.1-v5.3 storage format.

constexpr uint32_t MAGIC = 0x53544751;

struct PositionRecord {

  uint32_t magic;

  float referenceQ1;
  float referenceQ2;

  int32_t motor1Steps;
  int32_t motor2Steps;

  uint32_t valid;

  uint32_t circleOK;
  uint32_t radialOK;
  uint32_t spiralOK;
};

float referenceQ1 = 0.0f;
float referenceQ2 = 180.0f;

std::atomic<long> pos1{0};
std::atomic<long> pos2{0};

// =====================================================
// LED HARDWARE
// =====================================================

constexpr int LED_PIN = 8;
constexpr int NUM_LEDS = 300;

// Preserve the electrical brightness limit.
// 100% user brightness means 25/255 hardware brightness.

constexpr int LED_LIMIT = 25;

Adafruit_NeoPixel strip(
  NUM_LEDS,
  LED_PIN,
  NEO_GRBW + NEO_KHZ800
);

String ledMode = "solid";

uint32_t ledColor = 0xE9B86B;

int ledBrightness = 100;

uint32_t rainbowCycle = 16000;
uint32_t lastLEDUpdate = 0;

// =====================================================
// LCD
// =====================================================

LiquidCrystal_I2C lcd(0x27,16,2);

String previousTop = "";
String previousBottom = "";

uint32_t lastLCDUpdate = 0;

// =====================================================
// MICROPHONE HARDWARE
// =====================================================
//
// INMP441:
// VDD -> 3.3V
// GND -> GND
// L/R -> GND
// SD  -> GPIO 11
// SCK -> GPIO 12
// WS  -> GPIO 13
//
// =====================================================

constexpr int MIC_SD = 11;
constexpr int MIC_SCK = 12;
constexpr int MIC_WS = 13;

constexpr int MIC_SAMPLE_RATE = 16000;
constexpr int MIC_BUFFER_SIZE = 512;

I2SClass microphone;

TaskHandle_t audioTaskHandle = nullptr;

// =====================================================
// AMBIENT INTELLIGENCE CONFIGURATION
// =====================================================

// INMP441 nominal sensitivity:
// -26 dBFS at 94 dB SPL.
//
// Broadband sound estimate, not calibrated dBA.

constexpr float DEFAULT_MIC_SPL_OFFSET = 120.0f;

constexpr float DEFAULT_LEVEL_2_ENTER = 70.0f;
constexpr float DEFAULT_LEVEL_3_ENTER = 80.0f;

constexpr float SOUND_HYSTERESIS = 4.0f;

constexpr uint32_t LEVEL_UP_TIME = 6000;
constexpr uint32_t LEVEL_DOWN_TIME = 12000;

constexpr uint32_t MIC_WARMUP_TIME = 3000;
constexpr uint32_t AUDIO_TIMEOUT = 2000;

constexpr int LEVEL_1_SPEED_PERCENT = 100;
constexpr int LEVEL_2_SPEED_PERCENT = 105;
constexpr int LEVEL_3_SPEED_PERCENT = 110;

constexpr uint32_t LEVEL_1_COLOR = 0xFFDBAD;
constexpr uint32_t LEVEL_2_COLOR = 0xFF8500;
constexpr uint32_t LEVEL_3_COLOR = 0xFF0000;

constexpr int LEVEL_1_BRIGHTNESS = 35;
constexpr int LEVEL_2_BRIGHTNESS = 70;
constexpr int LEVEL_3_BRIGHTNESS = 100;

std::atomic<bool> ambientEnabled{true};
std::atomic<bool> microphoneReady{false};
std::atomic<bool> audioValid{false};

std::atomic<int> ambientLevel{1};
std::atomic<int> soundDbX100{0};

std::atomic<int> speedMultiplierX100{100};

// Integer atomic values avoid shared float races.

std::atomic<int> level2ThresholdX100{7000};
std::atomic<int> level3ThresholdX100{8000};

std::atomic<int> micCorrectionX100{0};

std::atomic<uint32_t> lastValidAudio{0};

int lastReportedAmbientLevel = -1;
bool previousAudioValid = false;

float ambientR = 255.0f;
float ambientG = 219.0f;
float ambientB = 173.0f;

float ambientBrightness = 35.0f;

uint32_t lastLEDOutput = 0xFFFFFFFF;

bool lastLEDAmbient = false;

// =====================================================
// MOTION STATE
// =====================================================

enum MotionState {

  IDLE,
  RUNNING,
  COMPLETE,
  STOPPED
};

std::atomic<int> motionState{IDLE};

std::atomic<bool> stopRequested{false};
std::atomic<bool> paused{false};

std::atomic<uint32_t> pulses1{0};
std::atomic<uint32_t> pulses2{0};

std::atomic<int> reachedTargets{0};

std::atomic<int> rpm1x100{0};
std::atomic<int> rpm2x100{0};

bool completionReported = true;
bool timerReady = false;

bool remoteMotion = false;
bool homeMotion = false;
bool jogMotion = false;

// Immutable while the motor timer is running.

bool ambientMotionAllowed = false;

float activeRPMLimit = MAX_RPM;

String activePattern = "none";
String completedTest = "";
String lastRejection = "";

float motionRate = 160.0f;

int lastDrawingMilestone = -1;

uint32_t motionStartedAt = 0;

// =====================================================
// TRAJECTORY STORAGE
// =====================================================

struct Target {

  long m1;
  long m2;
};

constexpr int MAX_TARGETS = 8000;

Target plan[MAX_TARGETS];

int planCount = 0;
int planIndex = 0;

int approachTargets = 0;

bool approachReported = false;

long planned1 = 0;
long planned2 = 0;

long drawingStart1 = 0;
long drawingStart2 = 0;

uint32_t plannedPulses = 0;
uint32_t totalMajor = 0;
uint32_t completedMajor = 0;

// =====================================================
// DDA STATE
// =====================================================

bool segmentLoaded = false;

long segmentDX = 0;
long segmentDY = 0;

long segmentAbsX = 0;
long segmentAbsY = 0;

long segmentMajor = 0;
long segmentDone = 0;

long errorX = 0;
long errorY = 0;

int direction1 = 1;
int direction2 = 1;

float phaseAccumulator = 0.0f;
float currentRate = 0.0f;

esp_timer_handle_t motorTimer = nullptr;

// =====================================================
// LOGGING
// =====================================================

void eventLog(
  const char* category,
  const String& message
) {

  Serial.printf(
    "[%lu ms] [%s] %s\n",
    millis(),
    category,
    message.c_str()
  );
}

bool busy() {

  return motionState.load() == RUNNING;
}

bool available() {

  return
    !busy() &&
    completionReported &&
    timerReady;
}

// =====================================================
// MATHEMATICAL UTILITIES
// =====================================================

float rad(float degrees) {

  return degrees*PI_F/180.0f;
}

float deg(float radians) {

  return radians*180.0f/PI_F;
}

float unwrapNear(
  float angle,
  float reference
) {

  return angle+
    360.0f*roundf(
      (reference-angle)/360.0f
    );
}

float normalizedDegrees(float angle) {

  float value = fmodf(angle,360.0f);

  if (value<0.0f) {

    value += 360.0f;
  }

  return value;
}

int patternGCD(int a,int b) {

  while (b!=0) {

    int temp = b;

    b = a%b;
    a = temp;
  }

  return abs(a);
}

bool supportedPattern(
  const String& pattern
) {

  return
    pattern=="spiral" ||
    pattern=="rings" ||
    pattern=="rose" ||
    pattern=="spiro" ||
    pattern=="liss" ||
    pattern=="star" ||
    pattern=="square" ||
    pattern=="ripple";
}

bool complexPattern(
  const String& pattern
) {

  return
    pattern=="spiro" ||
    pattern=="liss" ||
    pattern=="star" ||
    pattern=="square" ||
    pattern=="ripple";
}

String patternName(
  const String& pattern
) {

  if (pattern=="spiral") return "Spiral";
  if (pattern=="rings") return "Rings";
  if (pattern=="rose") return "Rose";
  if (pattern=="spiro") return "Spirograph";
  if (pattern=="liss") return "Lissajous";
  if (pattern=="star") return "Star";
  if (pattern=="square") return "Square Spiral";
  if (pattern=="ripple") return "Ripple";
  if (pattern=="circle") return "Circle";
  if (pattern=="radial") return "Radial Test";
  if (pattern=="test-spiral") return "Test Spiral";

  return pattern;
}

// =====================================================
// AMBIENT INTELLIGENCE UTILITIES
// =====================================================

const char* ambientLevelName(int level) {

  switch (level) {

    case 1: return "Still";
    case 2: return "Social";
    case 3: return "Alive";

    default: return "Still";
  }
}

bool validAudioNow() {

  return

    microphoneReady.load() &&

    audioValid.load() &&

    (
      millis()-lastValidAudio.load()
      <= AUDIO_TIMEOUT
    );
}

int effectiveAmbientLevel() {

  if (
    !ambientEnabled.load() ||
    !validAudioNow()
  ) {

    return 1;
  }

  return ambientLevel.load();
}

float ambientSpeedMultiplier() {

  if (
    !ambientEnabled.load() ||
    !validAudioNow()
  ) {

    return 1.0f;
  }

  return speedMultiplierX100.load()/100.0f;
}

void setAmbientLevel(int level) {

  level = constrain(level,1,3);

  int speedPercent =
    LEVEL_1_SPEED_PERCENT;

  if (level==2) {

    speedPercent =
      LEVEL_2_SPEED_PERCENT;

  } else if (level==3) {

    speedPercent =
      LEVEL_3_SPEED_PERCENT;
  }

  speedMultiplierX100.store(
    speedPercent
  );

  ambientLevel.store(level);
}

// =====================================================
// AMBIENT SETTINGS PERSISTENCE
// =====================================================

void restoreAmbientSettings() {

  if (!storageReady) return;

  ambientEnabled.store(

    preferences.getBool(
      "ambient",true
    )
  );

  int t2 = preferences.getInt(
    "audio_t2",7000
  );

  int t3 = preferences.getInt(
    "audio_t3",8000
  );

  int correction = preferences.getInt(
    "audio_corr",0
  );

  if (
    t2<4500 ||
    t2>9000 ||
    t3<t2+500 ||
    t3>10500
  ) {

    t2 = 7000;
    t3 = 8000;
  }

  level2ThresholdX100.store(t2);
  level3ThresholdX100.store(t3);

  micCorrectionX100.store(

    constrain(
      correction,
      -2000,
      2000
    )
  );
}

bool saveAmbientSettings() {

  if (!storageReady) return false;

  bool ok = true;

  ok = preferences.putBool(
    "ambient",
    ambientEnabled.load()
  ) > 0 && ok;

  ok = preferences.putInt(
    "audio_t2",
    level2ThresholdX100.load()
  ) == sizeof(int32_t) && ok;

  ok = preferences.putInt(
    "audio_t3",
    level3ThresholdX100.load()
  ) == sizeof(int32_t) && ok;

  ok = preferences.putInt(
    "audio_corr",
    micCorrectionX100.load()
  ) == sizeof(int32_t) && ok;

  return ok;
}

// =====================================================
// MICROPHONE RMS PROCESSING
// =====================================================

float calculateSoundPower(
  const int32_t* samples,
  size_t count
) {

  if (count<32) {

    return -1.0f;
  }

  constexpr float NORMALIZER =
    1.0f/2147483648.0f;

  float sum = 0.0f;
  float sumSquares = 0.0f;

  for (size_t i=0;i<count;i++) {

    // INMP441 24-bit samples occupy
    // the upper bits of a 32-bit I2S word.

    float value =
      samples[i]*NORMALIZER;

    sum += value;

    sumSquares += value*value;
  }

  float mean = sum/count;

  // Remove the DC component.

  float variance =
    sumSquares/count-mean*mean;

  return fmaxf(variance,0.0f);
}

float powerToEstimatedSPL(
  float power
) {

  float rms = sqrtf(
    fmaxf(power,1.0e-15f)
  );

  // Relative to full-scale sine RMS.

  float dbfs =
    20.0f*log10f(
      rms*sqrtf(2.0f)
    );

  float correction =
    micCorrectionX100.load()/100.0f;

  float estimatedSPL =
    dbfs+
    DEFAULT_MIC_SPL_OFFSET+
    correction;

  return constrain(
    estimatedSPL,
    20.0f,
    120.0f
  );
}

// =====================================================
// ROOM ACTIVITY CLASSIFICATION
// =====================================================

void classifyRoom(
  float soundDb,
  int& pendingLevel,
  uint32_t& pendingSince
) {

  uint32_t now = millis();

  int current =
    ambientLevel.load();

  int desired = current;

  float level2Enter =
    level2ThresholdX100.load()/100.0f;

  float level3Enter =
    level3ThresholdX100.load()/100.0f;

  float level2Exit =
    level2Enter-SOUND_HYSTERESIS;

  float level3Exit =
    level3Enter-SOUND_HYSTERESIS;

  switch (current) {

    case 1:

      if (soundDb>=level3Enter) {

        desired = 3;

      } else if (
        soundDb>=level2Enter
      ) {

        desired = 2;
      }

      break;

    case 2:

      if (soundDb>=level3Enter) {

        desired = 3;

      } else if (
        soundDb<level2Exit
      ) {

        desired = 1;
      }

      break;

    case 3:

      if (soundDb<level2Exit) {

        desired = 1;

      } else if (
        soundDb<level3Exit
      ) {

        desired = 2;
      }

      break;

    default:

      desired = 1;

      break;
  }

  if (desired==current) {

    pendingLevel = current;
    pendingSince = now;

    return;
  }

  if (desired!=pendingLevel) {

    pendingLevel = desired;
    pendingSince = now;

    return;
  }

  uint32_t requiredTime =
    desired>current ?
    LEVEL_UP_TIME :
    LEVEL_DOWN_TIME;

  if (
    now-pendingSince >= requiredTime
  ) {

    setAmbientLevel(desired);

    pendingLevel = desired;
    pendingSince = now;
  }
}

// =====================================================
// INDEPENDENT AUDIO PROCESSING TASK
// =====================================================

void microphoneTask(void* parameter) {

  static int32_t samples[
    MIC_BUFFER_SIZE
  ];

  float blockPowerSum = 0.0f;
  int validBlocks = 0;

  float smoothedPower = 0.0f;

  bool smoothingInitialized = false;

  uint32_t startupTime = millis();

  uint32_t lastClassification =
    millis();

  int pendingLevel = 1;

  uint32_t pendingSince = millis();

  while (true) {

    size_t bytesRead =
      microphone.readBytes(

        (char*)samples,

        sizeof(samples)
      );

    size_t count =
      bytesRead/sizeof(int32_t);

    if (count<32) {

      if (
        millis()-lastValidAudio.load()>
        AUDIO_TIMEOUT
      ) {

        audioValid.store(false);

        setAmbientLevel(1);

        smoothingInitialized = false;

        blockPowerSum = 0.0f;
        validBlocks = 0;

        pendingLevel = 1;
        pendingSince = millis();
      }

      vTaskDelay(
        pdMS_TO_TICKS(20)
      );

      continue;
    }

    float power =
      calculateSoundPower(
        samples,
        count
      );

    // An all-zero or constant stream is
    // treated as a disconnected/invalid mic.

    if (
      !isfinite(power) ||
      power<=0.0f
    ) {

      if (
        millis()-lastValidAudio.load()>
        AUDIO_TIMEOUT
      ) {

        audioValid.store(false);

        setAmbientLevel(1);

        smoothingInitialized = false;

        blockPowerSum = 0.0f;
        validBlocks = 0;

        pendingLevel = 1;
        pendingSince = millis();
      }

      vTaskDelay(
        pdMS_TO_TICKS(10)
      );

      continue;
    }

    lastValidAudio.store(millis());

    blockPowerSum += power;
    validBlocks++;

    uint32_t now = millis();

    // Half-second acoustic energy windows.

    if (
      now-lastClassification>=500 &&
      validBlocks>0
    ) {

      float averagePower =
        blockPowerSum/validBlocks;

      blockPowerSum = 0.0f;
      validBlocks = 0;

      lastClassification = now;

      if (!smoothingInitialized) {

        smoothedPower = averagePower;

        smoothingInitialized = true;

      } else {

        // Smooth several seconds of room activity.

        smoothedPower =
          0.85f*smoothedPower+
          0.15f*averagePower;
      }

      float estimatedDb =
        powerToEstimatedSPL(
          smoothedPower
        );

      soundDbX100.store(

        lroundf(
          estimatedDb*100.0f
        )
      );

      if (
        now-startupTime>=
        MIC_WARMUP_TIME
      ) {

        audioValid.store(true);

        if (ambientEnabled.load()) {

          classifyRoom(

            estimatedDb,

            pendingLevel,

            pendingSince
          );

        } else {

          setAmbientLevel(1);

          pendingLevel = 1;
          pendingSince = now;
        }
      }
    }

    // Do not monopolize a processor core.

    vTaskDelay(1);
  }
}

// =====================================================
// MICROPHONE INITIALIZATION
// =====================================================

void initializeMicrophone() {

  eventLog(
    "MIC",
    "Initializing INMP441"
  );

  microphone.setPins(

    MIC_SCK,

    MIC_WS,

    -1,

    MIC_SD
  );

  if (!microphone.begin(

    I2S_MODE_STD,

    MIC_SAMPLE_RATE,

    I2S_DATA_BIT_WIDTH_32BIT,

    I2S_SLOT_MODE_MONO,

    I2S_STD_SLOT_LEFT

  )) {

    microphoneReady.store(false);

    eventLog(
      "MIC",
      "Initialization failed"
    );

    eventLog(
      "SYSTEM",
      "Manual motor and LED control available"
    );

    return;
  }

  microphone.setTimeout(100);

  BaseType_t result = xTaskCreate(

    microphoneTask,

    "still_audio",

    4096,

    nullptr,

    1,

    &audioTaskHandle
  );

  if (result!=pdPASS) {

    microphone.end();

    microphoneReady.store(false);

    eventLog(
      "MIC",
      "Audio task creation failed"
    );

    return;
  }

  microphoneReady.store(true);

  eventLog(
    "MIC",
    "I2S initialized: 16 kHz, 32-bit left slot"
  );

  eventLog(
    "MIC",
    "SD=11 | SCK=12 | WS=13"
  );

  eventLog(
    "AMBIENT",
    ambientEnabled.load() ?
    "Automatic room response enabled" :
    "Manual mode enabled"
  );

  eventLog(
    "AMBIENT",
    "Still=100% | Social=105% | Alive=110%"
  );

  eventLog(
    "AMBIENT",
    "Social threshold="+

    String(
      level2ThresholdX100.load()/100.0f,
      1
    )+" dB"
  );

  eventLog(
    "AMBIENT",
    "Alive threshold="+

    String(
      level3ThresholdX100.load()/100.0f,
      1
    )+" dB"
  );
}

// =====================================================
// AMBIENT EVENT LOGGING
// =====================================================

void reportAmbientEvents() {

  bool valid = validAudioNow();

  if (valid!=previousAudioValid) {

    previousAudioValid = valid;

    eventLog(
      "MIC",
      valid ?
      "Valid audio detected" :
      "Audio unavailable; normal speed restored"
    );
  }

  int level =
    effectiveAmbientLevel();

  if (
    level==lastReportedAmbientLevel
  ) {

    return;
  }

  lastReportedAmbientLevel = level;

  if (!ambientEnabled.load()) {

    return;
  }

  eventLog(
    "AMBIENT",

    "Level "+String(level)+

    " - "+ambientLevelName(level)+

    " | Estimated SPL="+

    String(
      soundDbX100.load()/100.0f,
      1
    )+" dB"+

    " | Requested speed multiplier="+

    String(
      ambientSpeedMultiplier(),
      2
    )
  );
}

// =====================================================
// KINEMATICS
// =====================================================

bool validJoint(
  float q1,
  float q2
) {

  return

    isfinite(q1) &&
    isfinite(q2) &&

    q1>=Q1_MIN &&
    q1<=Q1_MAX &&

    q2>=Q2_MIN &&
    q2<=Q2_MAX;
}

void forwardKinematics(
  float q1,
  float q2,
  float& x,
  float& y
) {

  float base =
    remainderf(q1,360.0f);

  x =

    L1*cosf(rad(base))+

    L2*cosf(rad(base+q2));

  y =

    L1*sinf(rad(base))+

    L2*sinf(rad(base+q2));
}

void jointToSteps(
  float q1,
  float q2,
  long& m1,
  long& m2
) {

  float dq1 =
    q1-referenceQ1;

  float dq2 =
    q2-referenceQ2;

  m1 = lroundf(

    SIGN1*(A*dq1+B*dq2)*

    STEPS_PER_REV/360.0f
  );

  m2 = lroundf(

    SIGN2*(C*dq1+D*dq2)*

    STEPS_PER_REV/360.0f
  );
}

void stepsToJoint(
  long m1,
  long m2,
  float& q1,
  float& q2
) {

  float a1 =
    SIGN1*m1*360.0f/
    STEPS_PER_REV;

  float a2 =
    SIGN2*m2*360.0f/
    STEPS_PER_REV;

  float determinant =
    A*D-B*C;

  q1 =

    referenceQ1+

    (D*a1-B*a2)/
    determinant;

  q2 =

    referenceQ2+

    (-C*a1+A*a2)/
    determinant;
}

bool validMotorTarget(
  long m1,
  long m2
) {

  float q1,q2;

  stepsToJoint(
    m1,m2,q1,q2
  );

  return

    isfinite(q1) &&
    isfinite(q2) &&

    q1>=Q1_MIN-0.2f &&
    q1<=Q1_MAX+0.2f &&

    q2>=Q2_MIN-0.2f &&
    q2<=Q2_MAX+0.2f;
}

bool inverseKinematics(
  float x,
  float y,
  float previousQ1,
  float& q1,
  float& q2
) {

  if (
    !isfinite(x) ||
    !isfinite(y)
  ) {

    return false;
  }

  float radius =
    hypotf(x,y);

  if (
    radius<MIN_RADIUS-0.05f ||
    radius>MAX_RADIUS+0.05f
  ) {

    return false;
  }

  float cosine =

    (x*x+y*y-L1*L1-L2*L2)/

    (2.0f*L1*L2);

  if (

    !isfinite(cosine) ||

    cosine<=-1.0f ||

    cosine>=1.0f

  ) {

    return false;
  }

  float elbow =
    acosf(cosine);

  float base =

    atan2f(y,x)-

    atan2f(

      L2*sinf(elbow),

      L1+L2*cosf(elbow)
    );

  q1 = unwrapNear(

    deg(base),

    previousQ1
  );

  q2 = deg(elbow);

  return validJoint(q1,q2);
}

void motorPositionToXY(
  long m1,
  long m2,
  float& x,
  float& y
) {

  float q1,q2;

  stepsToJoint(
    m1,m2,q1,q2
  );

  forwardKinematics(
    q1,q2,x,y
  );
}

void currentXY(
  float& x,
  float& y
) {

  motorPositionToXY(

    pos1.load(),

    pos2.load(),

    x,y
  );
}

void logPosition() {

  float q1,q2,x,y;

  stepsToJoint(

    pos1.load(),

    pos2.load(),

    q1,q2
  );

  forwardKinematics(
    q1,q2,x,y
  );

  eventLog(

    "POSITION",

    "Base="+

    String(
      normalizedDegrees(q1),
      2
    )+

    " | Relative elbow="+

    String(q2,2)
  );

  eventLog(

    "POSITION",

    "X="+String(x,2)+

    " Y="+String(y,2)+

    " R="+String(hypotf(x,y),2)+

    " mm"
  );

  eventLog(

    "POSITION",

    "M1="+String(pos1.load())+

    " | M2="+String(pos2.load())
  );
}

// =====================================================
// POSITION PERSISTENCE
// =====================================================

bool savePosition(bool valid) {

  if (!storageReady) {

    return false;
  }

  PositionRecord record = {};

  record.magic = MAGIC;

  record.referenceQ1 = referenceQ1;
  record.referenceQ2 = referenceQ2;

  record.motor1Steps = pos1.load();
  record.motor2Steps = pos2.load();

  record.valid = valid ? 1 : 0;

  record.circleOK = circleApproved;
  record.radialOK = radialApproved;
  record.spiralOK = spiralApproved;

  return preferences.putBytes(

    "position",

    &record,

    sizeof(record)

  ) == sizeof(record);
}

bool rebasePosition() {

  if (
    busy() ||
    !positionKnown
  ) {

    return false;
  }

  float q1,q2;

  stepsToJoint(

    pos1.load(),

    pos2.load(),

    q1,q2
  );

  if (
    fabsf(q1-referenceQ1)<3600.0f
  ) {

    return true;
  }

  long turns = lroundf(

    (q1-referenceQ1)/360.0f
  );

  long shift1 = lroundf(

    SIGN1*A*turns*
    STEPS_PER_REV
  );

  long shift2 = lroundf(

    SIGN2*C*turns*
    STEPS_PER_REV
  );

  long new1 =
    pos1.load()-shift1;

  long new2 =
    pos2.load()-shift2;

  if (
    !validMotorTarget(
      new1,new2
    )
  ) {

    return false;
  }

  pos1.store(new1);
  pos2.store(new2);

  eventLog(

    "POSITION",

    "Equivalent base coordinates rebased"
  );

  return true;
}

void restorePosition() {

  storageReady =

    preferences.begin(
      "stillcart51",
      false
    );

  if (!storageReady) {

    eventLog(

      "ERROR",

      "Position storage unavailable"
    );

    return;
  }

  if (

    preferences.getBytesLength(
      "position"
    )

    != sizeof(PositionRecord)

  ) {

    eventLog(

      "POSITION",

      "One-time physical reference required"
    );

    return;
  }

  PositionRecord record = {};

  size_t bytes =

    preferences.getBytes(

      "position",

      &record,

      sizeof(record)
    );

  if (

    bytes!=sizeof(record) ||

    record.magic!=MAGIC ||

    !validJoint(

      record.referenceQ1,

      record.referenceQ2
    )

  ) {

    eventLog(

      "POSITION",

      "Stored record unavailable or invalid"
    );

    return;
  }

  referenceQ1 =
    record.referenceQ1;

  referenceQ2 =
    record.referenceQ2;

  pos1.store(
    record.motor1Steps
  );

  pos2.store(
    record.motor2Steps
  );

  circleApproved =
    record.circleOK;

  radialApproved =
    record.radialOK;

  spiralApproved =
    record.spiralOK;

  if (

    record.valid!=1 ||

    !validMotorTarget(

      record.motor1Steps,

      record.motor2Steps
    )

  ) {

    positionKnown = false;

    eventLog(

      "POSITION",

      "Previous movement interrupted"
    );

    eventLog(

      "POSITION",

      "Stored estimate requires verification"
    );

    return;
  }

  positionKnown = true;

  if (

    !rebasePosition() ||

    !savePosition(true)

  ) {

    positionKnown = false;

    eventLog(

      "ERROR",

      "Position restore failed"
    );

    return;
  }

  eventLog(

    "POSITION",

    "Last completed position restored"
  );

  eventLog(

    "HOME",

    "Base="+String(referenceQ1,2)+

    " Elbow="+String(referenceQ2,2)
  );

  logPosition();

  eventLog(

    "SYSTEM",

    spiralApproved ?

    "Previous motion approvals restored" :

    "Motion verification required"
  );
}

bool setReference(
  float q1,
  float q2
) {

  if (

    !available() ||

    !validJoint(q1,q2)

  ) {

    return false;
  }

  if (!savePosition(false)) {

    return false;
  }

  referenceQ1 =
    normalizedDegrees(q1);

  referenceQ2 = q2;

  pos1.store(0);
  pos2.store(0);

  pulses1.store(0);
  pulses2.store(0);

  reachedTargets.store(0);

  plannedPulses = 0;
  planCount = 0;
  approachTargets = 0;

  circleApproved = false;
  radialApproved = false;
  spiralApproved = false;

  completedTest = "";

  positionKnown = true;

  activePattern = "none";

  motionState.store(IDLE);

  if (!savePosition(true)) {

    positionKnown = false;

    return false;
  }

  eventLog(

    "POSITION",

    "Initial reference permanently stored"
  );

  eventLog(

    "HOME",

    "Calculated home established"
  );

  logPosition();

  return true;
}

bool recoverReference(
  float q1,
  float q2
) {

  if (

    !available() ||

    !storageReady ||

    !validJoint(q1,q2)

  ) {

    return false;
  }

  if (

    preferences.getBytesLength(
      "position"
    )

    !=sizeof(PositionRecord)

  ) {

    return false;
  }

  PositionRecord record = {};

  size_t bytes =

    preferences.getBytes(

      "position",

      &record,

      sizeof(record)
    );

  if (

    bytes!=sizeof(record) ||

    record.magic!=MAGIC ||

    !validJoint(

      record.referenceQ1,

      record.referenceQ2
    )

  ) {

    return false;
  }

  referenceQ1 =
    record.referenceQ1;

  referenceQ2 =
    record.referenceQ2;

  q1 = unwrapNear(

    q1,

    referenceQ1
  );

  if (!validJoint(q1,q2)) {

    return false;
  }

  long m1,m2;

  jointToSteps(
    q1,q2,m1,m2
  );

  if (!validMotorTarget(m1,m2)) {

    return false;
  }

  if (!savePosition(false)) {

    return false;
  }

  pos1.store(m1);
  pos2.store(m2);

  pulses1.store(0);
  pulses2.store(0);

  reachedTargets.store(0);

  plannedPulses = 0;
  planCount = 0;
  approachTargets = 0;

  completedTest = "";
  activePattern = "none";

  positionKnown = true;

  motionState.store(IDLE);

  circleApproved =
    record.circleOK;

  radialApproved =
    record.radialOK;

  spiralApproved =
    record.spiralOK;

  if (!savePosition(true)) {

    positionKnown = false;

    return false;
  }

  eventLog(

    "POSITION",

    "Physical position recovered"
  );

  eventLog(

    "HOME",

    "Original home retained"
  );

  logPosition();

  return true;
}

bool atHome() {

  if (

    !positionKnown ||

    busy()

  ) {

    return false;
  }

  float q1,q2;

  stepsToJoint(

    pos1.load(),

    pos2.load(),

    q1,q2
  );

  return

    fabsf(

      remainderf(
        q1-referenceQ1,
        360.0f
      )

    )<0.2f &&

    fabsf(
      q2-referenceQ2
    )<0.2f;
}

// =====================================================
// TRAJECTORY PLANNER
// =====================================================

void resetPlan() {

  planCount = 0;

  planned1 = pos1.load();
  planned2 = pos2.load();

  plannedPulses = 0;
  totalMajor = 0;

  approachTargets = 0;
  approachReported = false;
}

bool addMotorTarget(
  long m1,
  long m2
) {

  if (

    positionKnown &&

    !validMotorTarget(m1,m2)

  ) {

    return false;
  }

  long dx =
    labs(m1-planned1);

  long dy =
    labs(m2-planned2);

  if (dx==0 && dy==0) {

    return true;
  }

  if (planCount>=MAX_TARGETS) {

    eventLog(

      "PLAN",

      "Trajectory capacity exceeded"
    );

    return false;
  }

  plan[planCount++] = {
    m1,m2
  };

  plannedPulses += dx+dy;

  totalMajor += max(dx,dy);

  planned1 = m1;
  planned2 = m2;

  return true;
}

bool addJointTarget(
  float q1,
  float q2
) {

  if (!validJoint(q1,q2)) {

    return false;
  }

  long m1,m2;

  jointToSteps(
    q1,q2,m1,m2
  );

  return addMotorTarget(
    m1,m2
  );
}

bool addCartesianTarget(
  float x,
  float y
) {

  float previousQ1,previousQ2;

  float q1,q2;

  stepsToJoint(

    planned1,

    planned2,

    previousQ1,

    previousQ2
  );

  if (

    !inverseKinematics(

      x,y,

      previousQ1,

      q1,q2
    )

  ) {

    return false;
  }

  return addJointTarget(
    q1,q2
  );
}

bool addPolarTarget(
  float radius,
  float angle
) {

  return addCartesianTarget(

    CENTER_X+
    radius*cosf(angle),

    CENTER_Y+
    radius*sinf(angle)
  );
}

bool addJointTransition(
  float targetQ1,
  float targetQ2
) {

  float initialQ1,initialQ2;

  stepsToJoint(

    planned1,

    planned2,

    initialQ1,

    initialQ2
  );

  if (
    !validJoint(targetQ1,targetQ2)
  ) {

    return false;
  }

  float distance = fmaxf(

    fabsf(
      targetQ1-initialQ1
    ),

    fabsf(
      targetQ2-initialQ2
    )
  );

  int samples = max(

    1,

    (int)ceilf(
      distance/JOINT_INCREMENT
    )
  );

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    float q1 =

      initialQ1+

      (targetQ1-initialQ1)*t;

    float q2 =

      initialQ2+

      (targetQ2-initialQ2)*t;

    q1 = constrain(
      q1,Q1_MIN,Q1_MAX
    );

    q2 = constrain(
      q2,Q2_MIN,Q2_MAX
    );

    if (!addJointTarget(q1,q2)) {

      return false;
    }
  }

  return true;
}

bool addStraightApproach(
  float targetX,
  float targetY
) {

  float initialX,initialY;

  motorPositionToXY(

    planned1,

    planned2,

    initialX,

    initialY
  );

  float distance = hypotf(

    targetX-initialX,

    targetY-initialY
  );

  int samples = max(

    1,

    (int)ceilf(

      distance/
      CARTESIAN_INCREMENT
    )
  );

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    if (

      !addCartesianTarget(

        initialX+
        (targetX-initialX)*t,

        initialY+
        (targetY-initialY)*t
      )

    ) {

      return false;
    }
  }

  return true;
}

bool approachStart(
  float radius,
  float angle
) {

  resetPlan();

  float x =
    radius*cosf(angle);

  float y =
    radius*sinf(angle);

  float q1,q2;

  float previousQ1,previousQ2;

  stepsToJoint(

    planned1,

    planned2,

    previousQ1,

    previousQ2
  );

  if (

    !inverseKinematics(

      x,y,

      previousQ1,

      q1,q2
    )

  ) {

    return false;
  }

  if (addStraightApproach(x,y)) {

    eventLog(

      "PLAN",

      "Cartesian approach validated"
    );

  } else {

    resetPlan();

    if (
      !addJointTransition(q1,q2)
    ) {

      return false;
    }

    eventLog(

      "PLAN",

      "Joint-space approach validated"
    );
  }

  approachTargets = planCount;

  drawingStart1 = planned1;
  drawingStart2 = planned2;

  eventLog(

    "PLAN",

    "Start XY="+

    String(x,2)+

    ","+String(y,2)
  );

  return true;
}

// =====================================================
// ANNULAR PATH ADAPTER
// =====================================================

struct PathCursor {

  float x;
  float y;

  float radius;
  float angle;

  bool initialized;
};

PathCursor cursor = {};

void rotatePoint(
  float x,
  float y,
  float angle,
  float& rx,
  float& ry
) {

  rx =

    x*cosf(angle)-

    y*sinf(angle);

  ry =

    x*sinf(angle)+

    y*cosf(angle);
}

bool beginSafePath(
  float x,
  float y,
  float fallbackAngle
) {

  if (

    !isfinite(x) ||

    !isfinite(y)

  ) {

    return false;
  }

  float r =
    hypotf(x,y);

  float a =

    r>0.001f ?

    atan2f(y,x) :

    fallbackAngle;

  float safeR = constrain(

    r,

    MIN_RADIUS,

    MAX_RADIUS
  );

  if (
    !approachStart(safeR,a)
  ) {

    return false;
  }

  cursor.x = x;
  cursor.y = y;

  cursor.radius = safeR;
  cursor.angle = a;

  cursor.initialized = true;

  return true;
}

bool appendSafePoint(
  float x,
  float y
) {

  if (

    !cursor.initialized ||

    !isfinite(x) ||

    !isfinite(y)

  ) {

    return false;
  }

  float r =
    hypotf(x,y);

  float a =

    r>0.001f ?

    atan2f(y,x) :

    cursor.angle;

  float delta = remainderf(

    a-cursor.angle,

    TAU_F
  );

  float safeR = constrain(

    r,

    MIN_RADIUS,

    MAX_RADIUS
  );

  float distance = hypotf(

    safeR*cosf(a) -

    cursor.radius*
      cosf(cursor.angle),

    safeR*sinf(a) -

    cursor.radius*
      sinf(cursor.angle)
  );

  int radialSamples = max(

    1,

    (int)ceilf(
      distance/1.5f
    )
  );

  int angularSamples = max(

    1,

    (int)ceilf(

      fabsf(delta)/
      rad(2.0f)
    )
  );

  int samples = max(

    radialSamples,

    angularSamples
  );

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    float ri =

      cursor.radius+

      (safeR-cursor.radius)*t;

    float ai =

      cursor.angle+

      delta*t;

    if (!addPolarTarget(ri,ai)) {

      return false;
    }
  }

  cursor.x = x;
  cursor.y = y;

  cursor.radius = safeR;

  cursor.angle = remainderf(

    cursor.angle+delta,

    TAU_F
  );

  return true;
}

bool appendSafeLine(
  float x,
  float y
) {

  if (!cursor.initialized) {

    return false;
  }

  float x0 = cursor.x;
  float y0 = cursor.y;

  float dx = x-x0;
  float dy = y-y0;

  float length =
    hypotf(dx,dy);

  int samples = max(

    1,

    (int)ceilf(
      length/1.5f
    )
  );

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    if (

      !appendSafePoint(

        x0+dx*t,

        y0+dy*t
      )

    ) {

      return false;
    }
  }

  return true;
}

// =====================================================
// CIRCLE GENERATOR
// =====================================================

bool addCircle(
  float radius,
  float offset
) {

  for (

    int i=1;

    i<=SAMPLES_PER_REV;

    i++

  ) {

    float theta =

      offset+

      TAU_F*i/
      SAMPLES_PER_REV;

    if (

      !addPolarTarget(
        radius,
        theta
      )

    ) {

      return false;
    }
  }

  return true;
}

// =====================================================
// RADIAL LINE GENERATOR
// =====================================================

bool addRadialLine(
  float startRadius,
  float endRadius,
  float angle
) {

  int samples = max(

    1,

    (int)ceilf(

      fabsf(
        endRadius-startRadius
      )/

      CARTESIAN_INCREMENT
    )
  );

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    float radius =

      startRadius+

      (endRadius-startRadius)*t;

    if (
      !addPolarTarget(radius,angle)
    ) {

      return false;
    }
  }

  return true;
}

// =====================================================
// SPIRAL GENERATOR
// =====================================================

bool addSpiral(
  float innerRadius,
  float outerRadius,
  int turns,
  float offset
) {

  int samples =
    turns*SAMPLES_PER_REV;

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    float radius =

      innerRadius+

      (outerRadius-innerRadius)*t;

    float angle =

      offset+

      TAU_F*turns*t;

    if (

      !addPolarTarget(
        radius,angle
      )

    ) {

      return false;
    }
  }

  return true;
}

// =====================================================
// SPIROGRAPH
// =====================================================

bool buildSpirograph(
  float outerRadius,
  int detail,
  float offset
) {

  int frequency =
    constrain(detail,1,7)+2;

  constexpr float s = 0.34f;

  int samples = max(

    1440,

    frequency*240
  );

  float x0,y0;

  rotatePoint(

    outerRadius,

    0.0f,

    offset,

    x0,y0
  );

  if (

    !beginSafePath(

      x0,y0,

      offset
    )

  ) {

    return false;
  }

  for (int i=1;i<=samples;i++) {

    float a =
      TAU_F*i/samples;

    float x =

      outerRadius*(

        (1.0f-s)*cosf(a)+

        s*cosf(frequency*a)
      );

    float y =

      outerRadius*(

        (1.0f-s)*sinf(a)-

        s*sinf(frequency*a)
      );

    float rx,ry;

    rotatePoint(

      x,y,

      offset,

      rx,ry
    );

    if (
      !appendSafePoint(rx,ry)
    ) {

      return false;
    }
  }

  eventLog(

    "PLAN",

    "Spirograph loops="+

    String(frequency+1)
  );

  return true;
}

// =====================================================
// LISSAJOUS
// =====================================================

bool buildLissajous(
  float outerRadius,
  int detail,
  float offset
) {

  const int frequencies[5][2] = {

    {3,2},
    {3,4},
    {5,4},
    {5,6},
    {7,6}
  };

  int index = constrain(

    (detail-1)/2,

    0,

    4
  );

  int fx =
    frequencies[index][0];

  int fy =
    frequencies[index][1];

  float scale =

    outerRadius/
    sqrtf(2.0f);

  float x0,y0;

  rotatePoint(

    scale,

    0.0f,

    offset,

    x0,y0
  );

  if (

    !beginSafePath(

      x0,y0,

      offset
    )

  ) {

    return false;
  }

  int samples =
    max(fx,fy)*300;

  for (int i=1;i<=samples;i++) {

    float a =
      TAU_F*i/samples;

    float x =

      scale*

      sinf(
        fx*a+PI_F/2.0f
      );

    float y =

      scale*

      sinf(fy*a);

    float rx,ry;

    rotatePoint(

      x,y,

      offset,

      rx,ry
    );

    if (
      !appendSafePoint(rx,ry)
    ) {

      return false;
    }
  }

  eventLog(

    "PLAN",

    "Lissajous frequency="+

    String(fx)+

    ":"+String(fy)
  );

  return true;
}

// =====================================================
// STAR
// =====================================================

bool buildStar(
  float outerRadius,
  int detail,
  float offset
) {

  int vertices =
    constrain(detail,1,7)+4;

  int skip =
    vertices/2;

  while (

    skip>1 &&

    patternGCD(vertices,skip)>1

  ) {

    skip--;
  }

  float startAngle =

    offset-

    PI_F/2.0f;

  float x0 =

    outerRadius*
    cosf(startAngle);

  float y0 =

    outerRadius*
    sinf(startAngle);

  if (

    !beginSafePath(

      x0,y0,

      startAngle
    )

  ) {

    return false;
  }

  for (int i=1;i<=vertices;i++) {

    float angle =

      startAngle+

      TAU_F*i*skip/
      vertices;

    float x =
      outerRadius*cosf(angle);

    float y =
      outerRadius*sinf(angle);

    if (!appendSafeLine(x,y)) {

      return false;
    }
  }

  eventLog(

    "PLAN",

    "Star vertices="+

    String(vertices)+

    " | Skip="+String(skip)
  );

  return true;
}

// =====================================================
// SQUARE SPIRAL
// =====================================================

bool buildSquareSpiral(
  float outerRadius,
  int detail,
  float offset
) {

  int turns =
    constrain(detail,1,7)+3;

  int segments = turns*4;

  float vx[45];
  float vy[45];

  const int directionX[4] = {

    1,0,-1,0
  };

  const int directionY[4] = {

    0,-1,0,1
  };

  vx[0] = 0.0f;
  vy[0] = 0.0f;

  float minX = 0.0f;
  float maxX = 0.0f;

  float minY = 0.0f;
  float maxY = 0.0f;

  for (int i=0;i<segments;i++) {

    float length =
      i/2+1;

    vx[i+1] =

      vx[i]+

      directionX[i%4]*length;

    vy[i+1] =

      vy[i]+

      directionY[i%4]*length;

    minX =
      fminf(minX,vx[i+1]);

    maxX =
      fmaxf(maxX,vx[i+1]);

    minY =
      fminf(minY,vy[i+1]);

    maxY =
      fmaxf(maxY,vy[i+1]);
  }

  float cx =
    (minX+maxX)/2.0f;

  float cy =
    (minY+maxY)/2.0f;

  float maxR = 0.0f;

  for (int i=0;i<=segments;i++) {

    vx[i] -= cx;
    vy[i] -= cy;

    maxR = fmaxf(

      maxR,

      hypotf(vx[i],vy[i])
    );
  }

  if (maxR<0.001f) {

    return false;
  }

  float scale =
    outerRadius/maxR;

  for (int i=0;i<=segments;i++) {

    float rx,ry;

    rotatePoint(

      vx[i]*scale,

      vy[i]*scale,

      offset,

      rx,ry
    );

    vx[i] = rx;
    vy[i] = ry;
  }

  if (

    !beginSafePath(

      vx[0],

      vy[0],

      offset
    )

  ) {

    return false;
  }

  for (int i=1;i<=segments;i++) {

    if (

      !appendSafeLine(

        vx[i],

        vy[i]
      )

    ) {

      return false;
    }
  }

  eventLog(

    "PLAN",

    "Square spiral turns="+

    String(turns)
  );

  return true;
}

// =====================================================
// RIPPLE
// =====================================================

bool buildRipple(
  float outerRadius,
  int detail,
  float offset
) {

  int turns = 3;

  int waves =
    constrain(detail,1,7)+2;

  int samples = 1800;

  float range =
    outerRadius-MIN_RADIUS;

  float startRadius =

    MIN_RADIUS+

    0.20f*range;

  if (

    !approachStart(

      startRadius,

      offset
    )

  ) {

    return false;
  }

  for (int i=1;i<=samples;i++) {

    float t =
      (float)i/samples;

    float angle =

      TAU_F*turns*t;

    float baseline =

      0.20f+0.80f*t;

    float envelope =

      sinf(PI_F*t);

    float wave =

      0.07f*

      sinf(angle*waves)*

      envelope;

    float radius =

      MIN_RADIUS+

      range*(baseline+wave);

    radius = constrain(

      radius,

      MIN_RADIUS,

      outerRadius
    );

    if (

      !addPolarTarget(

        radius,

        offset+angle
      )

    ) {

      return false;
    }
  }

  eventLog(

    "PLAN",

    "Ripple turns="+String(turns)+

    " | Wave frequency="+String(waves)
  );

  return true;
}

// =====================================================
// MASTER PATTERN PLANNER
// =====================================================

bool buildPattern(
  const String& pattern,
  float radius,
  int detail,
  float rotation
) {

  float offset =
    rad(rotation);

  radius = constrain(

    radius,

    MIN_RADIUS+1.0f,

    MAX_RADIUS
  );

  detail =
    constrain(detail,1,7);

  cursor.initialized = false;

  // ---------- COMMISSIONING: CIRCLE -----------------

  if (pattern=="circle") {

    if (
      !approachStart(60.0f,offset)
    ) {

      return false;
    }

    if (
      !addCircle(60.0f,offset)
    ) {

      return false;
    }

    long net1 =
      planned1-drawingStart1;

    long net2 =
      planned2-drawingStart2;

    long expected1 =

      lroundf(

        SIGN1*A*
        STEPS_PER_REV
      );

    long expected2 =

      lroundf(

        SIGN2*C*
        STEPS_PER_REV
      );

    if (

      labs(net1-expected1)>2 ||

      labs(net2-expected2)>2

    ) {

      return false;
    }
  }

  // ---------- COMMISSIONING: RADIAL -----------------

  else if (pattern=="radial") {

    if (
      !approachStart(60.0f,offset)
    ) {

      return false;
    }

    if (

      !addRadialLine(

        60.0f,

        100.0f,

        offset
      )

    ) {

      return false;
    }

    eventLog(

      "TEST",

      "Expected radial extension: 40 mm"
    );
  }

  // ---------- COMMISSIONING: TEST SPIRAL ------------

  else if (pattern=="test-spiral") {

    if (
      !approachStart(40.0f,offset)
    ) {

      return false;
    }

    if (

      !addSpiral(

        40.0f,

        110.0f,

        1,

        offset
      )

    ) {

      return false;
    }
  }

  // ---------- PATTERN 1: FULL SPIRAL ----------------

  else if (pattern=="spiral") {

    int turns =
      2+2*detail;

    if (

      !approachStart(

        MIN_RADIUS,

        offset
      )

    ) {

      return false;
    }

    if (

      !addSpiral(

        MIN_RADIUS,

        radius,

        turns,

        offset
      )

    ) {

      return false;
    }

    eventLog(

      "PLAN",

      "Spiral turns="+String(turns)
    );

    eventLog(

      "PLAN",

      "Radius="+String(MIN_RADIUS,1)+

      " to "+String(radius,1)+" mm"
    );

    eventLog(

      "PLAN",

      "Radial pitch="+

      String(

        (radius-MIN_RADIUS)/
        turns,

        2
      )+" mm"
    );
  }

  // ---------- PATTERN 2: RINGS ----------------------

  else if (pattern=="rings") {

    int rings =
      3+detail;

    if (

      !approachStart(

        MIN_RADIUS,

        offset
      )

    ) {

      return false;
    }

    float previousRadius =
      MIN_RADIUS;

    for (int i=0;i<rings;i++) {

      float r =

        MIN_RADIUS+

        (radius-MIN_RADIUS)*

        i/(rings-1);

      if (i>0) {

        if (

          !addRadialLine(

            previousRadius,

            r,

            offset
          )

        ) {

          return false;
        }
      }

      if (!addCircle(r,offset)) {

        return false;
      }

      previousRadius = r;
    }

    eventLog(

      "PLAN",

      "Ring count="+String(rings)
    );
  }

  // ---------- PATTERN 3: ROSE -----------------------

  else if (pattern=="rose") {

    int petals =
      constrain(detail,3,7);

    if (petals%2==0) {

      petals++;
    }

    if (!approachStart(radius,offset)) {

      return false;
    }

    int samples =
      petals*360;

    for (int i=1;i<=samples;i++) {

      float theta =
        TAU_F*i/samples;

      float r =

        MIN_RADIUS+

        (radius-MIN_RADIUS)*

        (

          0.5f+

          0.5f*cosf(
            petals*theta
          )
        );

      if (

        !addPolarTarget(

          r,

          theta+offset
        )

      ) {

        return false;
      }
    }

    eventLog(

      "PLAN",

      "Rose petals="+String(petals)
    );
  }

  // ---------- PATTERN 4: SPIROGRAPH -----------------

  else if (pattern=="spiro") {

    if (

      !buildSpirograph(

        radius,

        detail,

        offset
      )

    ) {

      return false;
    }
  }

  // ---------- PATTERN 5: LISSAJOUS ------------------

  else if (pattern=="liss") {

    if (

      !buildLissajous(

        radius,

        detail,

        offset
      )

    ) {

      return false;
    }
  }

  // ---------- PATTERN 6: STAR -----------------------

  else if (pattern=="star") {

    if (

      !buildStar(

        radius,

        detail,

        offset
      )

    ) {

      return false;
    }
  }

  // ---------- PATTERN 7: SQUARE SPIRAL --------------

  else if (pattern=="square") {

    if (

      !buildSquareSpiral(

        radius,

        detail,

        offset
      )

    ) {

      return false;
    }
  }

  // ---------- PATTERN 8: RIPPLE ---------------------

  else if (pattern=="ripple") {

    if (

      !buildRipple(

        radius,

        detail,

        offset
      )

    ) {

      return false;
    }
  }

  else {

    return false;
  }

  float q1,q2,x,y;

  stepsToJoint(

    planned1,

    planned2,

    q1,q2
  );

  forwardKinematics(
    q1,q2,x,y
  );

  eventLog(

    "PLAN",

    "Final XY="+

    String(x,2)+

    ","+String(y,2)
  );

  eventLog(

    "PLAN",

    "Final radius="+

    String(hypotf(x,y),2)+

    " mm"
  );

  eventLog(

    "PLAN",

    "Drawing-only delta M1="+

    String(
      planned1-drawingStart1
    )+

    " M2="+

    String(
      planned2-drawingStart2
    )
  );

  return

    planCount>approachTargets &&

    plannedPulses>0;
}

// =====================================================
// HOME PLANNER
// =====================================================

bool buildHomePlan() {

  resetPlan();

  float q1,q2;

  stepsToJoint(

    planned1,

    planned2,

    q1,q2
  );

  float nearestHome =

    unwrapNear(

      referenceQ1,

      q1
    );

  return addJointTransition(

    nearestHome,

    referenceQ2
  );
}

// =====================================================
// SYNCHRONIZED DDA MOTOR CONTROLLER
// =====================================================

void finishMotion(int state) {

  digitalWrite(S1,LOW);
  digitalWrite(S2,LOW);

  currentRate = 0.0f;

  rpm1x100.store(0);
  rpm2x100.store(0);

  paused.store(false);

  segmentLoaded = false;

  motionState.store(state);
}

bool loadSegment() {

  while (planIndex<planCount) {

    segmentDX =

      plan[planIndex].m1-

      pos1.load();

    segmentDY =

      plan[planIndex].m2-

      pos2.load();

    segmentAbsX =
      labs(segmentDX);

    segmentAbsY =
      labs(segmentDY);

    segmentMajor = max(

      segmentAbsX,

      segmentAbsY
    );

    if (segmentMajor==0) {

      planIndex++;

      reachedTargets.store(
        planIndex
      );

      continue;
    }

    direction1 =

      segmentDX>=0 ?

      1 : -1;

    direction2 =

      segmentDY>=0 ?

      1 : -1;

    if (segmentAbsX>0) {

      digitalWrite(

        D1,

        direction1>0 ?
        HIGH : LOW
      );
    }

    if (segmentAbsY>0) {

      digitalWrite(

        D2,

        direction2>0 ?
        HIGH : LOW
      );
    }

    delayMicroseconds(
      DIR_SETUP_US
    );

    errorX = segmentMajor/2;
    errorY = segmentMajor/2;

    segmentDone = 0;

    segmentLoaded = true;

    return true;
  }

  return false;
}

void motorTick(void*) {

  if (!busy()) return;

  if (stopRequested.exchange(false)) {

    finishMotion(STOPPED);

    return;
  }

  if (paused.load()) {

    currentRate = 0.0f;

    phaseAccumulator = 0.0f;

    rpm1x100.store(0);
    rpm2x100.store(0);

    return;
  }

  if (!segmentLoaded) {

    if (!loadSegment()) {

      finishMotion(COMPLETE);

      return;
    }
  }

  float remaining =

    totalMajor-

    completedMajor-

    segmentDone;

  float targetRate =
    motionRate;

  // ===================================================
  // AMBIENT SPEED ADAPTATION
  //
  // Does not modify trajectory, step counts,
  // joint geometry or stored positions.
  //
  // Applies only during normal pattern drawing,
  // never during homing, jogging, commissioning,
  // or initial positioning.
  // ===================================================

  if (

    ambientMotionAllowed &&

    planIndex>=approachTargets

  ) {

    targetRate *=

      ambientSpeedMultiplier();

    targetRate = fminf(

      targetRate,

      activeRPMLimit*

      STEPS_PER_REV/60.0f
    );
  }

  // Approach speed remains unchanged.

  if (planIndex<approachTargets) {

    targetRate = fminf(

      targetRate,

      APPROACH_RPM*

      STEPS_PER_REV/60.0f
    );
  }

  float brakingRate = sqrtf(

    2.0f*ACCEL*

    fmaxf(
      1.0f,
      remaining
    )
  );

  targetRate = fminf(

    targetRate,

    brakingRate
  );

  float change =

    ACCEL*TIMER_US/

    1000000.0f;

  if (currentRate<targetRate) {

    currentRate = fminf(

      currentRate+change,

      targetRate
    );

  } else {

    currentRate = fmaxf(

      currentRate-change,

      targetRate
    );
  }

  phaseAccumulator +=

    currentRate*TIMER_US/

    1000000.0f;

  if (phaseAccumulator<1.0f) {

    return;
  }

  phaseAccumulator -= 1.0f;

  bool stepX = false;
  bool stepY = false;

  errorX += segmentAbsX;
  errorY += segmentAbsY;

  if (errorX>=segmentMajor) {

    errorX -= segmentMajor;

    stepX = true;
  }

  if (errorY>=segmentMajor) {

    errorY -= segmentMajor;

    stepY = true;
  }

  if (stepX) {

    digitalWrite(S1,HIGH);
  }

  if (stepY) {

    digitalWrite(S2,HIGH);
  }

  delayMicroseconds(
    STEP_WIDTH_US
  );

  if (stepX) {

    digitalWrite(S1,LOW);

    pos1.fetch_add(
      direction1
    );

    pulses1.fetch_add(1);
  }

  if (stepY) {

    digitalWrite(S2,LOW);

    pos2.fetch_add(
      direction2
    );

    pulses2.fetch_add(1);
  }

  segmentDone++;

  rpm1x100.store(

    lroundf(

      currentRate*

      segmentAbsX/
      segmentMajor*

      6000.0f/
      STEPS_PER_REV
    )
  );

  rpm2x100.store(

    lroundf(

      currentRate*

      segmentAbsY/
      segmentMajor*

      6000.0f/
      STEPS_PER_REV
    )
  );

  if (segmentDone>=segmentMajor) {

    if (

      pos1.load()!=
        plan[planIndex].m1 ||

      pos2.load()!=
        plan[planIndex].m2

    ) {

      finishMotion(STOPPED);

      return;
    }

    completedMajor +=
      segmentMajor;

    planIndex++;

    reachedTargets.store(
      planIndex
    );

    segmentLoaded = false;

    if (planIndex>=planCount) {

      finishMotion(COMPLETE);
    }
  }
}

// =====================================================
// START MOTION
// =====================================================

bool startPlan(
  const String& pattern,
  float rpm,
  bool fromWebsite,
  bool isHome,
  bool isJog
) {

  if (

    !available() ||

    planCount==0

  ) {

    return false;
  }

  if (!savePosition(false)) {

    eventLog(

      "ERROR",

      "Could not invalidate saved position"
    );

    return false;
  }

  activePattern = pattern;

  completedTest = "";

  remoteMotion = fromWebsite;
  homeMotion = isHome;
  jogMotion = isJog;

  ambientMotionAllowed =

    !isHome &&

    !isJog &&

    supportedPattern(pattern);

  activeRPMLimit =

    complexPattern(pattern) ?

    COMPLEX_PATTERN_MAX_RPM :

    MAX_RPM;

  rpm = constrain(

    rpm,

    MIN_RPM,

    activeRPMLimit
  );

  // Reserve speed headroom when ambient mode
  // is enabled at the beginning of a drawing.
  //
  // This permits the full 10% increase while
  // respecting previously established RPM limits.

  if (

    ambientMotionAllowed &&

    ambientEnabled.load() &&

    validAudioNow()

  ) {

    rpm = fminf(

      rpm,

      activeRPMLimit/1.10f
    );
  }

  motionRate =

    rpm*

    STEPS_PER_REV/60.0f;

  planIndex = 0;
  completedMajor = 0;

  segmentLoaded = false;

  phaseAccumulator = 0.0f;
  currentRate = 0.0f;

  reachedTargets.store(0);

  pulses1.store(0);
  pulses2.store(0);

  stopRequested.store(false);
  paused.store(false);

  completionReported = false;

  approachReported =
    isHome || isJog;

  lastDrawingMilestone = -1;

  lastRejection = "";

  motionStartedAt = millis();

  eventLog(

    "MOTOR",

    pattern+" started"
  );

  eventLog(

    "PLAN",

    String(planCount)+" targets"
  );

  eventLog(

    "PLAN",

    String(plannedPulses)+

    " total pulses"
  );

  eventLog(

    "MOTOR",

    "Base commanded RPM="+

    String(rpm,2)
  );

  eventLog(

    "MOTOR",

    "RPM ceiling="+

    String(activeRPMLimit,2)
  );

  if (ambientMotionAllowed) {

    eventLog(

      "AMBIENT",

      ambientEnabled.load() ?

      "Adaptive drawing speed enabled" :

      "Manual drawing speed"
    );
  }

  eventLog(

    "PLAN",

    "Nominal duration estimate="+

    String(

      totalMajor/motionRate,

      1

    )+" seconds"
  );

  motionState.store(RUNNING);

  return true;
}

// =====================================================
// PROGRESS
// =====================================================

float progress() {

  if (!plannedPulses) {

    return 0.0f;
  }

  return fminf(

    100.0f,

    100.0f*

    (
      pulses1.load()+
      pulses2.load()
    )/

    plannedPulses
  );
}

float drawingProgress() {

  int targets =

    planCount-

    approachTargets;

  if (targets<=0) {

    return progress();
  }

  int reached =

    reachedTargets.load()-

    approachTargets;

  return constrain(

    100.0f*reached/targets,

    0.0f,

    100.0f
  );
}

void reportDrawingMilestones() {

  if (

    !busy() ||

    paused.load()

  ) {

    return;
  }

  if (

    homeMotion ||

    jogMotion

  ) {

    return;
  }

  if (

    reachedTargets.load()

    < approachTargets

  ) {

    return;
  }

  float percentage =
    drawingProgress();

  int milestone = constrain(

    (int)(percentage/20.0f),

    0,

    5
  );

  if (
    milestone<=lastDrawingMilestone
  ) {

    return;
  }

  lastDrawingMilestone =
    milestone;

  float x,y;

  currentXY(x,y);

  eventLog(

    "DRAW",

    patternName(activePattern)+

    " | "+String(percentage,1)+

    "% | R="+

    String(hypotf(x,y),2)+

    " mm"
  );
}

// =====================================================
// MOTION COMPLETION
// =====================================================

void reportMotionEvents() {

  if (

    !completionReported &&

    !approachReported &&

    motionState.load()!=STOPPED &&

    reachedTargets.load()>=
      approachTargets

  ) {

    approachReported = true;

    eventLog(

      "DRAW",

      "Pattern start reached"
    );
  }

  if (completionReported) return;

  int state =
    motionState.load();

  if (

    state!=COMPLETE &&

    state!=STOPPED

  ) {

    return;
  }

  completionReported = true;

  if (state==STOPPED) {

    positionKnown = false;

    bool stored =
      savePosition(false);

    eventLog(
      "MOTOR",
      "Stopped"
    );

    eventLog(

      "POSITION",

      stored ?

      "Interrupted position estimate saved" :

      "Interrupted position storage failed"
    );

    eventLog(

      "POSITION",

      "Measured position verification required"
    );

    logPosition();

    return;
  }

  eventLog(

    "MOTOR",

    activePattern+" completed"
  );

  eventLog(

    "MOTOR",

    "M1 pulses="+

    String(pulses1.load())+

    " M2 pulses="+

    String(pulses2.load())
  );

  eventLog(

    "MOTOR",

    "Elapsed="+

    String(

      (millis()-motionStartedAt)/
      1000.0f,

      2

    )+" seconds"
  );

  if (

    pos1.load()!=planned1 ||

    pos2.load()!=planned2 ||

    pulses1.load()+pulses2.load()

      !=plannedPulses

  ) {

    positionKnown = false;

    savePosition(false);

    eventLog(

      "ERROR",

      "Final pulse accounting mismatch"
    );

    return;
  }

  if (

    !positionKnown ||

    !validMotorTarget(

      pos1.load(),

      pos2.load()
    )

  ) {

    positionKnown = false;

    savePosition(false);

    return;
  }

  if (!rebasePosition()) {

    positionKnown = false;

    savePosition(false);

    eventLog(

      "ERROR",

      "Coordinate rebasing failed"
    );

    return;
  }

  if (!savePosition(true)) {

    positionKnown = false;

    eventLog(

      "ERROR",

      "Final position storage failed"
    );

    return;
  }

  logPosition();

  if (!homeMotion && !jogMotion) {

    float x,y;

    currentXY(x,y);

    eventLog(

      "DRAW",

      patternName(activePattern)+

      " | 100% | Final R="+

      String(hypotf(x,y),2)+

      " mm"
    );
  }

  eventLog(

    "POSITION",

    "Final position permanently saved"
  );

  if (

    activePattern=="circle" ||

    activePattern=="radial" ||

    activePattern=="test-spiral"

  ) {

    completedTest =
      activePattern;

    eventLog(

      "TEST",

      "Physical verification pending"
    );
  }

  eventLog(

    "SYSTEM",

    "Ready for next pattern"
  );
}

// =====================================================
// WIFI
// =====================================================

void wifiEvent(
  WiFiEvent_t event,
  WiFiEventInfo_t info
) {

  if (

    event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED ||

    event==ARDUINO_EVENT_WIFI_STA_LOST_IP

  ) {

    if (busy()) {

      stopRequested.store(true);
    }
  }
}

void initializeWiFi() {

  WiFi.onEvent(
    wifiEvent
  );

  WiFi.mode(WIFI_STA);

  WiFi.setSleep(false);

  WiFi.setAutoReconnect(false);

  eventLog(

    "WIFI",

    "Connecting to "+

    String(WIFI_SSID)
  );

  WiFi.begin(

    WIFI_SSID,

    WIFI_PASSWORD
  );

  lastReconnect = millis();
}

void updateWiFi() {

  if (WiFi.status()==WL_CONNECTED) {

    String ip =

      WiFi.localIP().toString();

    if (

      !wifiConnected ||

      currentIP!=ip

    ) {

      wifiConnected = true;

      currentIP = ip;

      if (serverStarted) {

        server.stop();
      }

      server.begin();

      serverStarted = true;

      eventLog(

        "WIFI",

        "Connected: "+currentIP
      );

      eventLog(

        "HTTP",

        "Server ready"
      );
    }

    server.handleClient();

  } else {

    if (wifiConnected) {

      wifiConnected = false;

      websiteActive = false;

      if (busy()) {

        stopRequested.store(true);
      }

      if (serverStarted) {

        server.stop();

        serverStarted = false;
      }

      eventLog(

        "WIFI",

        "Connection lost"
      );
    }

    if (

      millis()-lastReconnect>=

      RECONNECT_INTERVAL

    ) {

      lastReconnect = millis();

      WiFi.reconnect();
    }
  }
}

bool fromGitHub() {

  return

    server.header("Origin")

    ==GITHUB_ORIGIN;
}

void websiteActivity() {

  if (!fromGitHub()) return;

  lastWebsiteSeen = millis();

  if (!websiteActive) {

    websiteActive = true;

    eventLog(

      "WEB",

      "GitHub website connected"
    );
  }
}

void checkWebsite() {

  if (

    websiteActive &&

    millis()-lastWebsiteSeen>

    WEBSITE_TIMEOUT

  ) {

    websiteActive = false;

    eventLog(

      "WEB",

      "Website polling inactive"
    );

    if (busy() && remoteMotion) {

      stopRequested.store(true);

      eventLog(

        "SAFETY",

        "Remote motion stop requested"
      );
    }
  }
}

// =====================================================
// HTTP UTILITIES
// =====================================================

void addHeaders() {

  server.sendHeader(

    "Access-Control-Allow-Origin",

    GITHUB_ORIGIN
  );

  server.sendHeader(

    "Access-Control-Allow-Methods",

    "GET, POST, OPTIONS"
  );

  server.sendHeader(

    "Access-Control-Allow-Headers",

    "Content-Type, Accept"
  );

  server.sendHeader(

    "Access-Control-Allow-Private-Network",

    "true"
  );

  server.sendHeader(

    "Cache-Control",

    "no-store"
  );
}

void sendJSON(
  int code,
  const String& body
) {

  addHeaders();

  server.send(

    code,

    "application/json",

    body
  );
}

void success() {

  sendJSON(

    200,

    "{\"success\":true,"
    "\"connected\":true}"
  );
}

void reject(
  int code,
  const char* message
) {

  String key =

    server.uri()+

    String(code)+

    message;

  if (key!=lastRejection) {

    lastRejection = key;

    eventLog(

      "REJECT",

      server.uri()+

      " HTTP "+String(code)+

      ": "+message
    );
  }

  JsonDocument doc;

  doc["success"] = false;

  doc["connected"] =
    wifiConnected;

  doc["error"] = message;

  doc["paused"] =
    paused.load();

  doc["moving"] =
    busy()&&!paused.load();

  doc["pattern"] =
    activePattern;

  doc["progress"] =
    progress();

  String output;

  serializeJson(
    doc,output
  );

  sendJSON(code,output);
}

bool readJSON(
  JsonDocument& doc
) {

  String body =
    server.arg("plain");

  if (body.length()>40000) {

    reject(
      413,
      "Payload too large"
    );

    return false;
  }

  if (!body.length()) {

    body = "{}";
  }

  if (

    deserializeJson(doc,body) ||

    !doc.is<JsonObject>()

  ) {

    reject(
      400,
      "Invalid JSON"
    );

    return false;
  }

  return true;
}

bool localOnly() {

  String origin =
    server.header("Origin");

  return

    origin.length()==0 ||

    origin=="http://"+currentIP;
}

// =====================================================
// STATUS API
// =====================================================

const char* stateName() {

  if (busy()) {

    if (paused.load()) {

      return "PAUSED";
    }

    if (homeMotion) {

      return "HOMING";
    }

    if (jogMotion) {

      return "MOTOR TEST";
    }

    if (

      reachedTargets.load()

      < approachTargets

    ) {

      return "APPROACHING";
    }

    return "DRAWING";
  }

  if (!positionKnown) {

    return "REFERENCE REQUIRED";
  }

  if (motionState.load()==COMPLETE) {

    return "COMPLETE";
  }

  return "READY";
}

void appendAmbientStatus(
  JsonDocument& doc
) {

  int level =
    effectiveAmbientLevel();

  doc["ambient_enabled"] =
    ambientEnabled.load();

  doc["microphone_ready"] =
    microphoneReady.load();

  doc["audio_valid"] =
    validAudioNow();

  doc["ambient_level"] = level;

  doc["ambient_name"] =
    ambientLevelName(level);

  if (validAudioNow()) {

    doc["estimated_spl_db"] =

      soundDbX100.load()/
      100.0f;

  } else {

    doc["estimated_spl_db"] =
      nullptr;
  }

  doc["ambient_speed_multiplier"] =
    ambientSpeedMultiplier();

  doc["level2_threshold"] =

    level2ThresholdX100.load()/
    100.0f;

  doc["level3_threshold"] =

    level3ThresholdX100.load()/
    100.0f;

  doc["mic_correction_db"] =

    micCorrectionX100.load()/
    100.0f;

  doc["ambient_color"] =

    level==3 ?

    "#ff0000" :

    level==2 ?

    "#ff8500" :

    "#ffdbad";

  doc["ambient_brightness"] =

    level==3 ?

    LEVEL_3_BRIGHTNESS :

    level==2 ?

    LEVEL_2_BRIGHTNESS :

    LEVEL_1_BRIGHTNESS;

  doc["led_hardware_limit"] =
    LED_LIMIT;

  if (busy()) {

    float baseRPM =

      motionRate*

      60.0f/
      STEPS_PER_REV;

    doc["base_drawing_rpm"] =
      baseRPM;

    doc["adaptive_target_rpm"] =

      ambientMotionAllowed ?

      fminf(

        baseRPM*
        ambientSpeedMultiplier(),

        activeRPMLimit

      ) :

      baseRPM;

  } else {

    doc["base_drawing_rpm"] = 0;

    doc["adaptive_target_rpm"] = 0;
  }
}

void sendMotionResponse(
  bool resumed
) {

  JsonDocument doc;

  doc["success"] = true;

  doc["connected"] =
    wifiConnected;

  doc["state"] =
    stateName();

  doc["pattern"] =
    activePattern;

  doc["paused"] =
    paused.load();

  doc["resumed"] = resumed;

  doc["busy"] = busy();

  doc["moving"] =
    busy()&&!paused.load();

  doc["progress"] =
    progress();

  doc["drawing_progress"] =
    drawingProgress();

  appendAmbientStatus(doc);

  String output;

  serializeJson(
    doc,output
  );

  sendJSON(200,output);
}

void handleStatus() {

  websiteActivity();

  reportMotionEvents();

  JsonDocument doc;

  doc["device"] =
    "Still Garden";

  doc["firmware"] =
    "5.4.0";

  doc["connected"] =
    wifiConnected;

  doc["wifi_connected"] =
    wifiConnected;

  doc["website_active"] =
    websiteActive;

  doc["ip"] =
    currentIP;

  doc["rssi"] =
    WiFi.RSSI();

  doc["state"] =
    stateName();

  doc["pattern"] =
    activePattern;

  doc["pattern_name"] =
    patternName(activePattern);

  doc["calibrated"] =
    positionKnown;

  doc["position_known"] =
    positionKnown;

  doc["position_feedback"] = false;

  doc["position_estimated"] = true;

  doc["timer_ok"] =
    timerReady;

  doc["at_home"] =
    atHome();

  doc["moving"] =
    busy()&&!paused.load();

  doc["paused"] =
    paused.load();

  doc["busy"] =
    busy();

  doc["progress"] =
    progress();

  doc["drawing_progress"] =
    drawingProgress();

  doc["motor1_steps"] =
    pos1.load();

  doc["motor2_steps"] =
    pos2.load();

  doc["motor1_pulses"] =
    pulses1.load();

  doc["motor2_pulses"] =
    pulses2.load();

  doc["motor1_rpm"] =

    paused.load() ?

    0.0f :

    rpm1x100.load()/100.0f;

  doc["motor2_rpm"] =

    paused.load() ?

    0.0f :

    rpm2x100.load()/100.0f;

  doc["circle_passed"] =
    circleApproved;

  doc["radial_passed"] =
    radialApproved;

  doc["spiral_passed"] =
    spiralApproved;

  doc["circle_executed"] =

    completedTest=="circle";

  doc["completed_test"] =
    completedTest;

  doc["home_q1"] =
    referenceQ1;

  doc["home_q2"] =
    referenceQ2;

  doc["link1_mm"] = L1;
  doc["link2_mm"] = L2;

  doc["center_x_mm"] = CENTER_X;
  doc["center_y_mm"] = CENTER_Y;

  doc["container_radius_mm"] =
    CONTAINER_RADIUS;

  doc["min_draw_radius_mm"] =
    MIN_RADIUS;

  doc["max_draw_radius_mm"] =
    MAX_RADIUS;

  doc["ratio1"] = RATIO1;
  doc["ratio2"] = RATIO2;

  doc["elapsed_s"] =

    busy() ?

    (millis()-motionStartedAt)/
    1000.0f :

    0.0f;

  doc["led_mode"] =

    ambientEnabled.load() &&
    validAudioNow() ?

    "ambient" :

    ledMode;

  doc["led_brightness"] =
    ledBrightness;

  doc["supported_pattern_count"] = 8;

  JsonArray patterns =

    doc["supported_patterns"]

    .to<JsonArray>();

  patterns.add("spiral");
  patterns.add("rings");
  patterns.add("rose");
  patterns.add("spiro");
  patterns.add("liss");
  patterns.add("star");
  patterns.add("square");
  patterns.add("ripple");

  appendAmbientStatus(doc);

  if (positionKnown) {

    float q1,q2,x,y;

    stepsToJoint(

      pos1.load(),

      pos2.load(),

      q1,q2
    );

    forwardKinematics(
      q1,q2,x,y
    );

    doc["q1"] = q1;

    doc["base_angle_deg"] =

      normalizedDegrees(q1);

    doc["q2"] = q2;

    doc["relative_elbow_deg"] =
      q2;

    doc["x_mm"] = x;
    doc["y_mm"] = y;

    doc["radius_mm"] =

      hypotf(x,y);
  }

  String output;

  serializeJson(
    doc,output
  );

  sendJSON(200,output);
}

// =====================================================
// AMBIENT CONTROL API
// =====================================================

void handleAmbientStatus() {

  websiteActivity();

  JsonDocument doc;

  doc["success"] = true;

  doc["enabled"] =
    ambientEnabled.load();

  appendAmbientStatus(doc);

  String output;

  serializeJson(
    doc,output
  );

  sendJSON(200,output);
}

void handleAmbientControl() {

  websiteActivity();

  JsonDocument doc;

  if (!readJSON(doc)) return;

  bool enabled =
    ambientEnabled.load();

  int t2 =
    level2ThresholdX100.load();

  int t3 =
    level3ThresholdX100.load();

  int correction =
    micCorrectionX100.load();

  if (
    doc["enabled"].is<bool>()
  ) {

    enabled =
      doc["enabled"].as<bool>();
  }

  if (
    !doc["level2_threshold"].isNull()
  ) {

    float value =

      doc["level2_threshold"] |
      NAN;

    if (

      !isfinite(value) ||

      value<45.0f ||

      value>90.0f

    ) {

      reject(

        422,

        "Social threshold must be 45-90 dB"
      );

      return;
    }

    t2 =
      lroundf(value*100.0f);
  }

  if (
    !doc["level3_threshold"].isNull()
  ) {

    float value =

      doc["level3_threshold"] |
      NAN;

    if (

      !isfinite(value) ||

      value>105.0f ||

      value<50.0f

    ) {

      reject(

        422,

        "Alive threshold must be 50-105 dB"
      );

      return;
    }

    t3 =
      lroundf(value*100.0f);
  }

  if (t3<t2+500) {

    reject(

      422,

      "Alive threshold must exceed Social by at least 5 dB"
    );

    return;
  }

  if (
    !doc["mic_correction_db"].isNull()
  ) {

    float value =

      doc["mic_correction_db"] |
      NAN;

    if (

      !isfinite(value) ||

      value<-20.0f ||

      value>20.0f

    ) {

      reject(

        422,

        "Microphone correction must be -20 to +20 dB"
      );

      return;
    }

    correction =
      lroundf(value*100.0f);
  }

  bool changed =

    enabled!=ambientEnabled.load() ||

    t2!=level2ThresholdX100.load() ||

    t3!=level3ThresholdX100.load() ||

    correction!=micCorrectionX100.load();

  ambientEnabled.store(
    enabled
  );

  level2ThresholdX100.store(t2);

  level3ThresholdX100.store(t3);

  micCorrectionX100.store(
    correction
  );

  if (!enabled) {

    setAmbientLevel(1);
  }

  if (changed) {

    // Avoid NVS writes during motor movement.
    // Temporary settings still take effect immediately.

    if (!busy()) {

      if (!saveAmbientSettings()) {

        eventLog(

          "AMBIENT",

          "Settings active but storage failed"
        );
      }

    } else {

      eventLog(

        "AMBIENT",

        "Live settings changed; save while idle"
      );
    }

    eventLog(

      "AMBIENT",

      enabled ?

      "Automatic room response enabled" :

      "Manual lighting and speed enabled"
    );
  }

  handleAmbientStatus();
}

void handleAmbientSave() {

  if (busy()) {

    reject(

      409,

      "Save ambient settings while idle"
    );

    return;
  }

  if (!saveAmbientSettings()) {

    reject(

      503,

      "Ambient settings storage failed"
    );

    return;
  }

  eventLog(

    "AMBIENT",

    "Settings permanently saved"
  );

  handleAmbientStatus();
}

// =====================================================
// REFERENCE API
// =====================================================

void handleSetReference() {

  reportMotionEvents();

  if (!localOnly()) {

    reject(
      403,
      "Local access required"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  float q1 =
    doc["q1"] | NAN;

  float q2 =
    doc["q2"] | NAN;

  bool confirmed =
    doc["confirmed"] | false;

  if (

    !confirmed ||

    !setReference(q1,q2)

  ) {

    reject(

      422,

      "Confirm actual base and relative elbow angles"
    );

    return;
  }

  success();
}

void handleRecoverReference() {

  reportMotionEvents();

  if (!localOnly()) {

    reject(
      403,
      "Local access required"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  float q1 =
    doc["q1"] | NAN;

  float q2 =
    doc["q2"] | NAN;

  bool confirmed =
    doc["confirmed"] | false;

  if (

    !confirmed ||

    !recoverReference(q1,q2)

  ) {

    reject(

      422,

      "Unable to recover measured position"
    );

    return;
  }

  success();
}

void handleSetHome() {

  reportMotionEvents();

  if (!localOnly()) {

    reject(
      403,
      "Local access required"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  if (

    !(doc["confirmed"] | false) ||

    !setReference(0.0f,180.0f)

  ) {

    reject(

      422,

      "Confirm actual folded reference"
    );

    return;
  }

  success();
}

// =====================================================
// COMMISSIONING TESTS
// =====================================================

void runTest(
  const String& pattern
) {

  reportMotionEvents();

  if (!localOnly()) {

    reject(
      403,
      "Local testing only"
    );

    return;
  }

  if (

    !available() ||

    !positionKnown

  ) {

    reject(

      409,

      "Controller busy or reference unknown"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  if (
    !(doc["confirmed"] | false)
  ) {

    reject(

      422,

      "Confirm physical clearance"
    );

    return;
  }

  if (

    pattern=="radial" &&

    !circleApproved

  ) {

    reject(
      409,
      "Approve circle first"
    );

    return;
  }

  if (

    pattern=="test-spiral" &&

    !radialApproved

  ) {

    reject(
      409,
      "Approve radial test first"
    );

    return;
  }

  if (pattern=="circle") {

    circleApproved = false;
    radialApproved = false;
    spiralApproved = false;

  } else if (pattern=="radial") {

    radialApproved = false;
    spiralApproved = false;

  } else {

    spiralApproved = false;
  }

  if (!savePosition(true)) {

    reject(
      503,
      "Position storage failed"
    );

    return;
  }

  if (

    !buildPattern(

      pattern,

      110.0f,

      1,

      0.0f
    ) ||

    !startPlan(

      pattern,

      TEST_RPM,

      false,

      false,

      false
    )

  ) {

    reject(

      422,

      "Test trajectory unavailable"
    );

    return;
  }

  sendMotionResponse(false);
}

void approveTest(
  const String& pattern
) {

  reportMotionEvents();

  if (!localOnly()) {

    reject(
      403,
      "Local approval only"
    );

    return;
  }

  if (

    !available() ||

    !positionKnown ||

    completedTest!=pattern

  ) {

    reject(

      409,

      "Complete corresponding physical test first"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  if (
    !(doc["confirmed"] | false)
  ) {

    reject(

      422,

      "Physical verification required"
    );

    return;
  }

  if (pattern=="circle") {

    circleApproved = true;

  } else if (pattern=="radial") {

    radialApproved = true;

  } else if (pattern=="test-spiral") {

    spiralApproved = true;
  }

  if (!savePosition(true)) {

    positionKnown = false;

    reject(

      503,

      "Approval storage failed"
    );

    return;
  }

  eventLog(

    "TEST",

    pattern+" physically approved"
  );

  success();
}

// =====================================================
// DRAW API
// =====================================================

void handleDraw() {

  websiteActivity();

  reportMotionEvents();

  JsonDocument doc;

  if (!readJSON(doc)) return;

  String command =
    doc["cmd"] | "";

  String pattern =
    doc["pattern"] | "";

  pattern.toLowerCase();

  if (command!="draw") {

    reject(
      400,
      "Invalid draw command"
    );

    return;
  }

  if (pattern=="spirograph") {

    pattern = "spiro";
  }

  if (pattern=="lissajous") {

    pattern = "liss";
  }

  if (

    pattern=="square_spiral" ||

    pattern=="square-spiral" ||

    pattern=="square spiral"

  ) {

    pattern = "square";
  }

  if (!supportedPattern(pattern)) {

    reject(

      422,

      "Available: spiral, rings, rose, "
      "spiro, liss, star, square, ripple"
    );

    return;
  }

  if (busy()) {

    if (pattern!=activePattern) {

      reject(

        409,

        "Another pattern is active"
      );

      return;
    }

    if (stopRequested.load()) {

      reject(
        409,
        "Controller stopping"
      );

      return;
    }

    if (paused.load()) {

      paused.store(false);

      eventLog(

        "MOTOR",

        "Existing pattern resumed"
      );

      sendMotionResponse(true);

      return;
    }

    sendMotionResponse(false);

    return;
  }

  if (!available()) {

    reject(
      409,
      "Controller unavailable"
    );

    return;
  }

  if (!positionKnown) {

    reject(

      409,

      "Recover or confirm physical reference"
    );

    return;
  }

  if (

    !circleApproved ||

    !radialApproved ||

    !spiralApproved

  ) {

    reject(

      409,

      "Complete physical motion verification"
    );

    return;
  }

  if (doc["loop"] | false) {

    reject(

      422,

      "Disable automatic repeat"
    );

    return;
  }

  int size = constrain(

    doc["size_pct"] | 100,

    10,

    100
  );

  int detail = constrain(

    doc["detail"] | 4,

    1,

    7
  );

  float rotation =

    doc["rotation_deg"] |
    0.0f;

  float speed =

    doc["speed_mm_s"] |
    90.0f;

  if (

    !isfinite(rotation) ||

    !isfinite(speed)

  ) {

    reject(
      422,
      "Invalid parameters"
    );

    return;
  }

  rotation =

    fmodf(rotation,360.0f);

  float radius =

    MIN_RADIUS+

    (MAX_RADIUS-MIN_RADIUS)*

    size/100.0f;

  float rpm =

    DEFAULT_DRAW_RPM+

    3.0f*constrain(

      (speed-90.0f)/310.0f,

      0.0f,

      1.0f
    );

  if (complexPattern(pattern)) {

    rpm = fminf(

      rpm,

      COMPLEX_PATTERN_MAX_RPM
    );
  }

  eventLog(

    "WEB",

    patternName(pattern)+

    " requested"
  );

  eventLog(

    "PLAN",

    "Outer radius="+

    String(radius,2)+

    " mm"
  );

  eventLog(

    "PLAN",

    "Detail="+String(detail)+

    " | Rotation="+String(rotation,1)
  );

  if (

    !buildPattern(

      pattern,

      radius,

      detail,

      rotation
    )

  ) {

    resetPlan();

    reject(

      422,

      "Trajectory exceeds modeled workspace "
      "or target capacity; reduce detail or size"
    );

    return;
  }

  if (

    !startPlan(

      pattern,

      rpm,

      fromGitHub(),

      false,

      false
    )

  ) {

    reject(

      503,

      "Motion unavailable"
    );

    return;
  }

  sendMotionResponse(false);
}

// =====================================================
// HOME API
// =====================================================

void handleHome() {

  websiteActivity();

  reportMotionEvents();

  if (

    !available() ||

    !positionKnown

  ) {

    reject(

      409,

      "Controller busy or reference unknown"
    );

    return;
  }

  if (atHome()) {

    success();

    return;
  }

  if (

    !buildHomePlan() ||

    !startPlan(

      "home",

      APPROACH_RPM,

      fromGitHub(),

      true,

      false
    )

  ) {

    reject(

      422,

      "Home trajectory unavailable"
    );

    return;
  }

  sendMotionResponse(false);
}

// =====================================================
// MAINTENANCE JOG
// =====================================================

void handleJog() {

  reportMotionEvents();

  if (!localOnly()) {

    reject(
      403,
      "Local access required"
    );

    return;
  }

  if (!available()) {

    reject(
      409,
      "Controller busy"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  int motor =
    doc["motor"] | 0;

  int steps =
    doc["steps"] | 16;

  bool confirmed =

    doc["confirmed"] |
    false;

  if (

    !confirmed ||

    motor<0 ||

    motor>2 ||

    steps==0 ||

    steps<-160 ||

    steps>160

  ) {

    reject(
      422,
      "Invalid jog"
    );

    return;
  }

  resetPlan();

  long m1 =
    pos1.load();

  long m2 =
    pos2.load();

  if (motor==0 || motor==1) {

    m1 += steps;
  }

  if (motor==0 || motor==2) {

    m2 += steps;
  }

  if (!addMotorTarget(m1,m2)) {

    reject(

      422,

      "Jog exceeds joint limits"
    );

    return;
  }

  if (

    !startPlan(

      "jog",

      TEST_RPM,

      false,

      false,

      true
    )

  ) {

    reject(
      503,
      "Jog unavailable"
    );

    return;
  }

  success();
}

// =====================================================
// PAUSE / RESUME
// =====================================================

void handlePause() {

  websiteActivity();

  reportMotionEvents();

  if (!busy()) {

    reject(

      409,

      "No active movement"
    );

    return;
  }

  JsonDocument doc;

  if (!readJSON(doc)) return;

  if (!doc["paused"].is<bool>()) {

    reject(

      400,

      "Supply paused:true or paused:false"
    );

    return;
  }

  if (stopRequested.load()) {

    reject(
      409,
      "Controller stopping"
    );

    return;
  }

  bool value =

    doc["paused"].as<bool>();

  if (paused.exchange(value)!=value) {

    eventLog(

      "MOTOR",

      value ?

      "Paused" :

      "Resumed"
    );
  }

  sendMotionResponse(!value);
}

void handleResume() {

  websiteActivity();

  reportMotionEvents();

  if (!busy()) {

    reject(

      409,

      "No active movement"
    );

    return;
  }

  if (stopRequested.load()) {

    reject(
      409,
      "Controller stopping"
    );

    return;
  }

  if (paused.exchange(false)) {

    eventLog(
      "MOTOR",
      "Resumed"
    );
  }

  sendMotionResponse(true);
}

// =====================================================
// STOP
// =====================================================

void handleStop() {

  websiteActivity();

  if (busy()) {

    if (!stopRequested.exchange(true)) {

      eventLog(

        "MOTOR",

        "Stop requested"
      );
    }
  }

  success();
}

// =====================================================
// MANUAL LED CONTROL
// =====================================================

void handleLED() {

  websiteActivity();

  JsonDocument doc;

  if (!readJSON(doc)) return;

  JsonVariantConst settings =

    doc.as<JsonVariantConst>();

  if (doc["led"].is<JsonObject>()) {

    settings =

      doc["led"]

      .as<JsonVariantConst>();
  }

  String mode =

    settings["mode"] |
    ledMode.c_str();

  // Ambient mode can also be selected
  // through the lighting API.

  if (mode=="ambient") {

    ambientEnabled.store(true);

    if (!busy()) {

      saveAmbientSettings();
    }

    eventLog(

      "AMBIENT",

      "Automatic lighting enabled"
    );

    handleAmbientStatus();

    return;
  }

  if (

    mode!="solid" &&

    mode!="rainbow" &&

    mode!="breathe" &&

    mode!="off" &&

    mode!="follow"

  ) {

    reject(

      422,

      "Unsupported LED mode"
    );

    return;
  }

  const char* hex =

    settings["color"] |
    "";

  uint32_t color =
    ledColor;

  if (strlen(hex)>0) {

    if (

      strlen(hex)!=7 ||

      hex[0]!='#'

    ) {

      reject(
        422,
        "Invalid LED color"
      );

      return;
    }

    for (int i=1;i<7;i++) {

      if (

        !isxdigit(
          (unsigned char)hex[i]
        )

      ) {

        reject(

          422,

          "Invalid LED color"
        );

        return;
      }
    }

    color = strtoul(

      hex+1,

      nullptr,

      16
    );
  }

  int brightness = constrain(

    settings["brightness"] |
    ledBrightness,

    0,

    100
  );

  int cycle = constrain(

    settings["rainbow_ms"] |

    (int)rainbowCycle,

    2000,

    60000
  );

  bool changed =

    mode!=ledMode ||

    color!=ledColor ||

    brightness!=ledBrightness ||

    cycle!=(int)rainbowCycle;

  ledMode = mode;
  ledColor = color;

  ledBrightness = brightness;

  rainbowCycle = cycle;

  // Store manual preferences in RAM without
  // silently overriding ambient mode.
  //
  // Explicitly disable ambient mode through
  // /api/ambient to use manual lighting.

  if (changed) {

    eventLog(

      "LED",

      ambientEnabled.load() ?

      "Manual lighting preference updated" :

      "Lighting updated"
    );
  }

  success();
}

// =====================================================
// AMBIENT AND MANUAL LED OUTPUT
// =====================================================

void updateLED() {

  uint32_t now =
    millis();

  if (now-lastLEDUpdate<35) {

    return;
  }

  lastLEDUpdate = now;

  bool useAmbient =

    ambientEnabled.load() &&

    validAudioNow();

  // Invalidate cached output after
  // switching between lighting modes.

  if (useAmbient!=lastLEDAmbient) {

    lastLEDAmbient =
      useAmbient;

    lastLEDOutput =
      0xFFFFFFFF;
  }

  if (useAmbient) {

    int level =
      effectiveAmbientLevel();

    uint32_t targetColor =
      LEVEL_1_COLOR;

    float targetBrightness =
      LEVEL_1_BRIGHTNESS;

    if (level==2) {

      targetColor =
        LEVEL_2_COLOR;

      targetBrightness =
        LEVEL_2_BRIGHTNESS;

    } else if (level==3) {

      targetColor =
        LEVEL_3_COLOR;

      targetBrightness =
        LEVEL_3_BRIGHTNESS;
    }

    float targetR =

      (targetColor>>16)&255;

    float targetG =

      (targetColor>>8)&255;

    float targetB =

      targetColor&255;

    constexpr float TRANSITION =
      0.035f;

    ambientR +=

      TRANSITION*

      (targetR-ambientR);

    ambientG +=

      TRANSITION*

      (targetG-ambientG);

    ambientB +=

      TRANSITION*

      (targetB-ambientB);

    ambientBrightness +=

      TRANSITION*

      (

        targetBrightness-

        ambientBrightness
      );

    float brightness =

      ambientBrightness/100.0f;

    uint32_t output = strip.Color(

      (uint8_t)lroundf(

        ambientR*brightness
      ),

      (uint8_t)lroundf(

        ambientG*brightness
      ),

      (uint8_t)lroundf(

        ambientB*brightness
      ),

      0
    );

    if (output!=lastLEDOutput) {

      strip.fill(output);

      strip.show();

      lastLEDOutput = output;
    }

    return;
  }

  // ---------- MANUAL LIGHTING -----------------------

  float brightness =

    ledBrightness/100.0f;

  uint32_t color =
    ledColor;

  if (ledMode=="off") {

    brightness = 0.0f;
  }

  if (ledMode=="rainbow") {

    uint16_t hue =

      (uint16_t)(

        (now%rainbowCycle)*

        65536ULL/
        rainbowCycle
      );

    color = strip.gamma32(

      strip.ColorHSV(hue)
    );
  }

  if (ledMode=="breathe") {

    float wave =
      sinf(now*0.0016f);

    brightness *=

      0.35f+

      0.65f*wave*wave;
  }

  uint8_t r =
    (color>>16)&255;

  uint8_t g =
    (color>>8)&255;

  uint8_t b =
    color&255;

  uint8_t w = 0;

  if (

    r==255 &&

    g==255 &&

    b==255

  ) {

    r = 0;
    g = 0;
    b = 0;

    w = 255;
  }

  // Manual follow mode.
  // LED index zero is assumed to align with
  // the garden's positive X direction.

  if (

    ledMode=="follow" &&

    positionKnown

  ) {

    float x,y;

    currentXY(x,y);

    float angle =
      atan2f(y,x);

    if (angle<0.0f) {

      angle += TAU_F;
    }

    int centerLED =

      (int)lroundf(

        angle/TAU_F*

        NUM_LEDS

      )%NUM_LEDS;

    static int previousCenter = -1;

    uint32_t baseOutput =
      strip.Color(

        r*brightness,

        g*brightness,

        b*brightness,

        w*brightness
      );

    if (

      centerLED!=previousCenter ||

      baseOutput!=lastLEDOutput

    ) {

      for (int i=0;i<NUM_LEDS;i++) {

        int distance =
          abs(i-centerLED);

        distance = min(

          distance,

          NUM_LEDS-distance
        );

        float intensity =

          0.08f+

          0.92f*expf(

            -0.5f*

            (

              distance/15.0f

            )*

            (

              distance/15.0f
            )
          );

        strip.setPixelColor(

          i,

          strip.Color(

            r*brightness*intensity,

            g*brightness*intensity,

            b*brightness*intensity,

            w*brightness*intensity
          )
        );
      }

      strip.show();

      previousCenter =
        centerLED;

      lastLEDOutput =
        baseOutput;
    }

    return;
  }

  uint32_t output =
    strip.Color(

      r*brightness,

      g*brightness,

      b*brightness,

      w*brightness
    );

  static String previousMode = "";

  if (

    output!=lastLEDOutput ||

    ledMode!=previousMode

  ) {

    strip.fill(output);

    strip.show();

    lastLEDOutput = output;

    previousMode = ledMode;
  }
}

// =====================================================
// LCD
// =====================================================

void lcdLine(
  int row,
  String value
) {

  value =
    value.substring(0,16);

  while (value.length()<16) {

    value += " ";
  }

  if (row==0) {

    if (previousTop==value) {

      return;
    }

    previousTop = value;

  } else {

    if (previousBottom==value) {

      return;
    }

    previousBottom = value;
  }

  lcd.setCursor(0,row);

  lcd.print(value);
}

void display(
  const String& top,
  const String& bottom
) {

  lcdLine(0,top);

  lcdLine(1,bottom);
}

String ambientLCDLabel() {

  int level =
    effectiveAmbientLevel();

  if (level==1) {

    return "Still";
  }

  if (level==2) {

    return "Social";
  }

  return "Alive";
}

void updateLCD() {

  if (millis()-lastLCDUpdate<250) {

    return;
  }

  lastLCDUpdate =
    millis();

  if (busy()) {

    if (paused.load()) {

      display(

        "Pattern Paused",

        String(
          (int)progress()
        )+"% | Resume"
      );

      return;
    }

    if (

      !homeMotion &&

      !jogMotion &&

      reachedTargets.load()<

      approachTargets

    ) {

      display(

        "Moving to Start",

        patternName(activePattern)
      );

      return;
    }

    if (homeMotion) {

      display(

        "Returning Home",

        String(
          (int)progress()
        )+"%"
      );

      return;
    }

    if (jogMotion) {

      display(

        "Motor Jog",

        String(
          (int)progress()
        )+"%"
      );

      return;
    }

    String line =

      String(
        (int)drawingProgress()
      )+"%";

    if (

      ambientEnabled.load() &&

      validAudioNow()

    ) {

      line +=

        " | "+

        ambientLCDLabel();

    } else {

      line += " | Manual";
    }

    display(

      patternName(activePattern),

      line
    );

    return;
  }

  if (!wifiConnected) {

    display(

      "Still Garden",

      "Connecting WiFi"
    );

    return;
  }

  if (!positionKnown) {

    display(

      "Verify Position",

      currentIP
    );

    return;
  }

  if (!circleApproved) {

    display(

      completedTest=="circle" ?

      "Approve Circle" :

      "Circle Test",

      currentIP
    );

    return;
  }

  if (!radialApproved) {

    display(

      completedTest=="radial" ?

      "Approve Radial" :

      "Radial Test",

      currentIP
    );

    return;
  }

  if (!spiralApproved) {

    display(

      completedTest=="test-spiral" ?

      "Approve Spiral" :

      "Spiral Test",

      currentIP
    );

    return;
  }

  // Alternate between room activity and
  // connectivity information when idle.

  if (

    ambientEnabled.load() &&

    validAudioNow() &&

    (millis()/4000)%2==0

  ) {

    display(

      "Room: "+ambientLCDLabel(),

      "Sound: "+

      String(

        soundDbX100.load()/
        100.0f,

        1

      )+" dB"
    );

    return;
  }

  if (motionState.load()==COMPLETE) {

    display(

      patternName(activePattern)+
      " done",

      "Position Saved"
    );

    return;
  }

  display(

    "Still - Ready",

    currentIP
  );
}

// =====================================================
// LOCAL CONTROL AND AMBIENT CONFIGURATION PAGE
// =====================================================

const char LOCAL_PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>

<meta name="viewport"
content="width=device-width,initial-scale=1">

<title>Still Garden 5.4</title>

<style>

* {
  box-sizing:border-box;
}

body {
  background:#15201c;
  color:#f2ead8;
  font:16px Arial,sans-serif;
  max-width:850px;
  margin:auto;
  padding:24px;
}

section {
  padding:20px;
  background:#25362f;
  border-radius:14px;
  margin:16px 0;
}

h1 {
  font-family:Georgia,serif;
  font-weight:normal;
  font-size:42px;
  margin-bottom:8px;
}

h2 {
  font-size:21px;
  margin-top:0;
}

button {
  background:#e9b86b;
  color:#18231d;
  border:0;
  border-radius:7px;
  padding:12px 16px;
  margin:5px;
  cursor:pointer;
}

button:disabled {
  opacity:.45;
  cursor:not-allowed;
}

.stop {
  background:#b83232;
  color:white;
}

input,select {
  padding:8px;
  margin:5px;
}

input[type=number] {
  width:85px;
}

pre {
  white-space:pre-wrap;
  overflow-wrap:anywhere;
}

canvas {
  max-width:350px;
  width:100%;
  background:#ded0b5;
  border-radius:50%;
}

.progress {
  height:12px;
  background:#14231b;
  border-radius:10px;
  overflow:hidden;
}

#bar {
  background:#e9b86b;
  width:0%;
  height:100%;
  transition:width .3s;
}

small {
  opacity:.8;
}

.pattern-grid {
  display:grid;
  grid-template-columns:
    repeat(auto-fit,minmax(130px,1fr));
  gap:7px;
  margin:15px 0;
}

.pattern-grid button {
  min-height:48px;
}

.controls {
  display:flex;
  flex-wrap:wrap;
  align-items:center;
}

.ambient-panel {
  border:1px solid #52695c;
}

.ambient-levels {
  display:grid;
  grid-template-columns:
    repeat(3,minmax(0,1fr));
  gap:10px;
  margin:18px 0;
}

.level-card {
  padding:15px;
  border-radius:10px;
  background:#192b22;
  border:2px solid transparent;
  transition:border-color .4s;
}

.level-card.active {
  border-color:var(--level-color);
}

.level-light {
  width:20px;
  height:20px;
  border-radius:50%;
  background:var(--level-color);
  margin-bottom:10px;
}

.level-card small {
  display:block;
  margin-top:8px;
}

.readouts {
  display:grid;
  grid-template-columns:
    repeat(3,minmax(0,1fr));
  gap:10px;
  margin:16px 0;
}

.readout {
  background:#192b22;
  padding:12px;
  border-radius:9px;
}

.readout strong {
  display:block;
  font-size:26px;
  margin-top:6px;
}

.sound-meter {
  height:12px;
  position:relative;
  background:#15201c;
  border-radius:8px;
  overflow:hidden;
}

#soundBar {
  width:0;
  height:100%;
  background:#ffdbad;
  transition:
    width .5s,
    background .5s;
}

#soundText {
  font-size:13px;
  opacity:.8;
}

@media(max-width:520px) {

  body {
    padding:12px;
  }

  .ambient-levels {
    gap:5px;
  }

  .level-card {
    padding:9px;
  }

  .readout strong {
    font-size:20px;
  }
}

</style>
</head>

<body>

<h1>Still Garden</h1>

<p>
Firmware 5.4 |
Eight patterns |
Ambient intelligence
</p>

<button class="stop"
onclick="api('/api/stop',{})">
STOP MOTORS
</button>

<section class="ambient-panel">

<h2>Ambient intelligence</h2>

<p>
The garden listens to the room and adapts
its drawing speed and lighting.
</p>

<div class="ambient-levels">

<div id="level1"
class="level-card"
style="--level-color:#ffdbad">

<div class="level-light"></div>

<strong>Still</strong>

<small>
Warm white<br>
35% brightness<br>
Normal speed
</small>

</div>

<div id="level2"
class="level-card"
style="--level-color:#ff8500">

<div class="level-light"></div>

<strong>Social</strong>

<small>
Orange<br>
70% brightness<br>
+5% speed
</small>

</div>

<div id="level3"
class="level-card"
style="--level-color:#ff0000">

<div class="level-light"></div>

<strong>Alive</strong>

<small>
Red<br>
100% brightness<br>
+10% speed
</small>

</div>

</div>

<div class="readouts">

<div class="readout">

<small>Room sound</small>

<strong id="db">--</strong>

</div>

<div class="readout">

<small>Activity</small>

<strong id="roomLevel">--</strong>

</div>

<div class="readout">

<small>Speed factor</small>

<strong id="speedFactor">1.00x</strong>

</div>

</div>

<div class="sound-meter">
<div id="soundBar"></div>
</div>

<p id="soundText">
Waiting for microphone data...
</p>

<button onclick="ambient(true)">
Enable Ambient Mode
</button>

<button onclick="ambient(false)">
Manual Mode
</button>

<p id="ambientState"></p>

<h3>Room thresholds</h3>

<label>
Orange threshold (dB)

<input id="threshold2"
type="number"
min="45"
max="90"
step="1"
value="70">

</label>

<br>

<label>
Red threshold (dB)

<input id="threshold3"
type="number"
min="50"
max="105"
step="1"
value="80">

</label>

<br>

<label>
Microphone correction (dB)

<input id="micCorrection"
type="number"
min="-20"
max="20"
step="0.5"
value="0">

</label>

<br>

<button onclick="applyThresholds()">
Apply Thresholds
</button>

<button onclick="api('/api/ambient/save',{})">
Save Settings
</button>

<button onclick="defaults()">
Restore Threshold Defaults
</button>

<p><small>

Room sound is an estimated broadband sound level.
The microphone does not count people or record audio.

Louder levels require sustained sound.
Lower levels return more slowly to avoid flickering.

</small></p>

</section>

<section>

<h2>Current Estimated Position</h2>

<canvas id="view"
width="350"
height="350"></canvas>

<pre id="summary">
Connecting...
</pre>

<div class="progress">
<div id="bar"></div>
</div>

</section>

<section>

<h2>Draw Patterns</h2>

<div class="controls">

<label>

Size (%)

<input id="size"
type="number"
value="100"
min="10"
max="100">

</label>

<label>

Detail

<input id="detail"
type="number"
value="4"
min="1"
max="7">

</label>

<label>

Rotation

<input id="rotation"
type="number"
value="0">

</label>

<label>

Speed

<input id="speed"
type="number"
value="90">

</label>

</div>

<div class="pattern-grid">

<button onclick="draw('spiral')">
Spiral
</button>

<button onclick="draw('rings')">
Rings
</button>

<button onclick="draw('rose')">
Rose
</button>

<button onclick="draw('spiro')">
Spirograph
</button>

<button onclick="draw('liss')">
Lissajous
</button>

<button onclick="draw('star')">
Star
</button>

<button onclick="draw('square')">
Square Spiral
</button>

<button onclick="draw('ripple')">
Ripple
</button>

</div>

<button onclick="api('/api/home',{})">
Go to Stored Home
</button>

<button id="pauseButton"
onclick="api('/api/pause',{paused:true})">
Pause
</button>

<button id="resumeButton"
onclick="api('/api/resume',{})">
Resume
</button>

<button class="stop"
onclick="api('/api/stop',{})">
STOP
</button>

<p><small>

All eight patterns use the stored position.

Ambient mode adjusts drawing speed without
altering the pattern geometry.

Existing maximum RPM limits remain active.

</small></p>

</section>

<section>

<h2>Physical Reference</h2>

<p>

Use only when initializing or recovering
an unknown physical position.

</p>

<label>

Base angle:

<input id="q1"
type="number"
step="0.1"
value="0">

</label>

<br>

<label>

Relative elbow:

<input id="q2"
type="number"
step="0.1"
value="180">

</label>

<br>

<button onclick="recover()">
Recover Current Position
</button>

<p><small>

Recovery retains the existing home
and previous motion approvals.

</small></p>

<button onclick="reference()">
Set New Reference and Home
</button>

<button onclick="folded()">
Set New Folded Home
</button>

<p><small>

Do not reset a valid reference between
normal drawing runs.

</small></p>

</section>

<section>

<h2>One-Time Motion Verification</h2>

<p>
Previous successful approvals are
restored automatically.
</p>

<p>
1. Centered 60 mm radius circle
</p>

<button onclick="test('circle')">
Run Circle
</button>

<button onclick="approve('circle')">
Approve Circle
</button>

<p>
2. Radial extension from 60 to 100 mm
</p>

<button onclick="test('radial')">
Run Radial Extension
</button>

<button onclick="approve('radial')">
Approve Radial Extension
</button>

<p>
3. Single-turn expanding spiral
</p>

<button onclick="test('spiral')">
Run One-Turn Spiral
</button>

<button onclick="approve('spiral')">
Approve One-Turn Spiral
</button>

</section>

<section>

<h2>Maintenance Motor Jog</h2>

<label>

Microsteps:

<input id="steps"
type="number"
value="16"
min="1"
max="160">

</label>

<br>

<button onclick="jog(1,-1)">
M1 -
</button>

<button onclick="jog(1,1)">
M1 +
</button>

<button onclick="jog(2,-1)">
M2 -
</button>

<button onclick="jog(2,1)">
M2 +
</button>

<br>

<button onclick="jog(0,-1)">
Both -
</button>

<button onclick="jog(0,1)">
Both +
</button>

</section>

<section>

<h2>Manual Lighting</h2>

<p><small>

Disable ambient mode to apply manual
lighting immediately.

</small></p>

<select id="mode">

<option value="solid">
Solid
</option>

<option value="rainbow">
Rainbow
</option>

<option value="breathe">
Breathe
</option>

<option value="follow">
Follow Ball
</option>

<option value="off">
Off
</option>

</select>

<input id="color"
type="color"
value="#e9b86b">

<input id="brightness"
type="number"
value="100"
min="0"
max="100">

<button onclick="led()">
Apply Manual Lighting
</button>

</section>

<section>

<h2>Diagnostics</h2>

<pre id="result"></pre>

<pre id="status"></pre>

</section>

<script>

const $ =
  id => document.getElementById(id);

async function api(path,body) {

  try {

    const response = await fetch(

      path,

      {

        method:'POST',

        headers:{

          'Content-Type':'application/json'
        },

        body:JSON.stringify(body)
      }
    );

    const result =
      await response.json();

    $('result').textContent =

      JSON.stringify(
        result,
        null,
        2
      );

    if(!response.ok) {

      alert(

        result.error ||

        'Request rejected'
      );

      return null;
    }

    await refresh();

    return result;

  } catch(error) {

    $('result').textContent =

      String(error);

    return null;
  }
}

// ========================================
// AMBIENT CONTROLS
// ========================================

function ambient(enabled) {

  api('/api/ambient',{

    enabled:enabled
  });
}

function applyThresholds() {

  api('/api/ambient',{

    level2_threshold:

      Number(
        $('threshold2').value
      ),

    level3_threshold:

      Number(
        $('threshold3').value
      ),

    mic_correction_db:

      Number(
        $('micCorrection').value
      )
  });
}

function defaults() {

  $('threshold2').value = 70;

  $('threshold3').value = 80;

  $('micCorrection').value = 0;

  applyThresholds();
}

let thresholdsLoaded = false;

function renderAmbient(data) {

  const enabled =
    !!data.ambient_enabled;

  const valid =
    !!data.audio_valid;

  const level =

    Number(
      data.ambient_level || 1
    );

  const color =

    data.ambient_color ||

    '#ffdbad';

  for(let i=1;i<=3;i++) {

    $('level'+i).classList.toggle(

      'active',

      enabled &&

      valid &&

      i===level
    );
  }

  $('ambientState').textContent =

    !enabled ?

    'Manual mode active' :

    !valid ?

    'Ambient enabled; waiting for valid audio' :

    'Automatic ambient mode active';

  $('db').textContent =

    valid ?

    Number(

      data.estimated_spl_db

    ).toFixed(1)+' dB' :

    '--';

  $('roomLevel').textContent =

    enabled && valid ?

    data.ambient_name :

    enabled ?

    'Waiting' :

    'Manual';

  $('speedFactor').textContent =

    Number(

      data.ambient_speed_multiplier ||
      1

    ).toFixed(2)+'x';

  let percentage = 0;

  if(valid) {

    percentage = Math.max(

      0,

      Math.min(

        100,

        (

          Number(
            data.estimated_spl_db
          )-30

        )/70*100
      )
    );
  }

  $('soundBar').style.width =

    percentage+'%';

  $('soundBar').style.background =

    color;

  $('soundText').textContent =

    valid ?

    'Orange: '+

    data.level2_threshold+

    ' dB | Red: '+

    data.level3_threshold+

    ' dB' :

    data.microphone_ready ?

    'Microphone initializing or audio unavailable' :

    'Microphone initialization failed';

  if(!thresholdsLoaded) {

    $('threshold2').value =

      data.level2_threshold;

    $('threshold3').value =

      data.level3_threshold;

    $('micCorrection').value =

      data.mic_correction_db;

    thresholdsLoaded = true;
  }
}

// ========================================
// POSITION CONTROLS
// ========================================

function reference() {

  if(!confirm(

    'Replace the existing home and reset '+
    'all motion approvals? Confirm actual angles.'

  )) return;

  api('/api/set-reference',{

    q1:Number($('q1').value),

    q2:Number($('q2').value),

    confirmed:true
  });
}

function recover() {

  if(!confirm(

    'Confirm that these are the measured '+
    'physical angles. Original home is retained.'

  )) return;

  api('/api/recover-reference',{

    q1:Number($('q1').value),

    q2:Number($('q2').value),

    confirmed:true
  });
}

function folded() {

  if(!confirm(

    'Is the base physically at zero and '+
    'relative elbow at 180 degrees? '+
    'This replaces the stored home.'

  )) return;

  api('/api/set-home',{

    confirmed:true
  });
}

function jog(motor,direction) {

  api('/api/jog',{

    motor:motor,

    steps:

      direction*

      Number(
        $('steps').value
      ),

    confirmed:true
  });
}

function test(name) {

  if(!confirm(

    'Confirm sufficient mechanical clearance. '+
    'Keep hands clear.'

  )) return;

  api('/api/test-'+name,{

    confirmed:true
  });
}

function approve(name) {

  if(!confirm(

    'Did physical motion match the expected '+
    'geometry without slip or binding?'

  )) return;

  api('/api/approve-'+name,{

    confirmed:true
  });
}

// ========================================
// DRAWING CONTROLS
// ========================================

function draw(pattern) {

  api('/api/draw',{

    cmd:'draw',

    pattern:pattern,

    size_pct:

      Number(
        $('size').value
      ),

    detail:

      Number(
        $('detail').value
      ),

    rotation_deg:

      Number(
        $('rotation').value
      ),

    speed_mm_s:

      Number(
        $('speed').value
      ),

    loop:false,

    smooth_after:false
  });
}

async function led() {

  const result = await api(

    '/api/ambient',

    {enabled:false}
  );

  if(!result) return;

  api('/api/led',{

    mode:$('mode').value,

    color:$('color').value,

    brightness:

      Number(
        $('brightness').value
      )
  });
}

// ========================================
// LIVE POSITION VISUALIZATION
// ========================================

function renderPosition(data) {

  const c = $('view');

  const ctx = c.getContext('2d');

  ctx.clearRect(
    0,0,350,350
  );

  const center = 175;

  const scale = 160/148;

  function circle(radius,color) {

    ctx.beginPath();

    ctx.arc(

      center,

      center,

      radius*scale,

      0,

      Math.PI*2
    );

    ctx.strokeStyle = color;

    ctx.lineWidth = 1;

    ctx.stroke();
  }

  circle(148,'#574a36');

  circle(130,'#7d876c');

  circle(20,'#b75a45');

  if(

    data.ambient_enabled &&

    data.audio_valid

  ) {

    ctx.beginPath();

    ctx.arc(

      center,

      center,

      145*scale,

      0,

      Math.PI*2
    );

    ctx.strokeStyle =
      data.ambient_color;

    ctx.lineWidth = 8;

    ctx.stroke();
  }

  if(!data.position_known) return;

  const q1 =

    data.q1*Math.PI/180;

  const ex =

    center+

    data.link1_mm*

    Math.cos(q1)*scale;

  const ey =

    center-

    data.link1_mm*

    Math.sin(q1)*scale;

  const bx =

    center+

    data.x_mm*scale;

  const by =

    center-

    data.y_mm*scale;

  ctx.beginPath();

  ctx.moveTo(center,center);

  ctx.lineTo(ex,ey);

  ctx.lineTo(bx,by);

  ctx.strokeStyle =
    '#364c41';

  ctx.lineWidth = 5;

  ctx.stroke();

  ctx.beginPath();

  ctx.arc(

    bx,by,

    5*scale,

    0,

    Math.PI*2
  );

  ctx.fillStyle =
    '#b87e32';

  ctx.fill();
}

// ========================================
// LIVE STATUS
// ========================================

let refreshing = false;

async function refresh() {

  if(refreshing) return;

  refreshing = true;

  try {

    const response = await fetch(

      '/api/status',

      {cache:'no-store'}
    );

    const data =
      await response.json();

    $('status').textContent =

      JSON.stringify(

        data,

        null,

        2
      );

    $('summary').textContent =

      'Firmware: '+data.firmware+

      '\nState: '+data.state+

      '\nPattern: '+data.pattern_name+

      '\nBase: '+

      (

        data.position_known ?

        Number(
          data.base_angle_deg
        ).toFixed(2)+' deg' :

        'Unknown'

      )+

      '\nRelative elbow: '+

      (

        data.position_known ?

        Number(
          data.q2
        ).toFixed(2)+' deg' :

        'Unknown'

      )+

      '\nRadius: '+

      (

        data.position_known ?

        Number(
          data.radius_mm
        ).toFixed(2)+' mm' :

        'Unknown'

      )+

      '\nM1 steps: '+

      data.motor1_steps+

      '\nM2 steps: '+

      data.motor2_steps+

      '\nM1 RPM: '+

      Number(

        data.motor1_rpm || 0

      ).toFixed(2)+

      '\nM2 RPM: '+

      Number(

        data.motor2_rpm || 0

      ).toFixed(2)+

      '\nAmbient: '+

      (

        data.ambient_enabled ?

        data.ambient_name :

        'Manual'

      )+

      '\nSound: '+

      (

        data.audio_valid ?

        Number(
          data.estimated_spl_db
        ).toFixed(1)+' dB' :

        'Unavailable'

      )+

      '\nCircle: '+

      (

        data.circle_passed ?

        'PASS' :

        'PENDING'

      )+

      '\nRadial: '+

      (

        data.radial_passed ?

        'PASS' :

        'PENDING'

      )+

      '\nSpiral: '+

      (

        data.spiral_passed ?

        'PASS' :

        'PENDING'

      )+

      '\nProgress: '+

      Number(

        data.progress || 0

      ).toFixed(1)+'%';

    $('bar').style.width =

      Number(

        data.progress || 0

      )+'%';

    $('pauseButton').disabled =

      !data.busy ||

      data.paused;

    $('resumeButton').disabled =

      !data.busy ||

      !data.paused;

    renderAmbient(data);

    renderPosition(data);

  } catch(error) {

    $('summary').textContent =

      'Connection unavailable';

  } finally {

    refreshing = false;
  }
}

setInterval(refresh,1000);

refresh();

</script>

</body>
</html>
)HTML";

// =====================================================
// SERIAL COMMANDS
// =====================================================

void serialCommands() {

  static String command = "";

  while (Serial.available()) {

    char c =
      Serial.read();

    if (c=='\r') continue;

    if (c=='\n') {

      command.trim();

      command.toUpperCase();

      if (command=="STOP") {

        if (busy()) {

          stopRequested.store(true);

          eventLog(

            "MOTOR",

            "Serial stop requested"
          );
        }

      } else if (command=="PAUSE") {

        if (busy()) {

          paused.store(true);

          eventLog(

            "MOTOR",

            "Serial pause"
          );
        }

      } else if (command=="RESUME") {

        if (

          busy() &&

          !stopRequested.load()

        ) {

          paused.store(false);

          eventLog(

            "MOTOR",

            "Serial resume"
          );
        }

      } else if (command=="POSITION") {

        if (!positionKnown) {

          eventLog(

            "POSITION",

            "Reference unknown; estimate follows"
          );
        }

        logPosition();

      } else if (command=="HOME") {

        if (

          available() &&

          positionKnown &&

          !atHome()

        ) {

          if (buildHomePlan()) {

            startPlan(

              "home",

              APPROACH_RPM,

              false,

              true,

              false
            );
          }
        }

      } else if (command=="PATTERNS") {

        eventLog(

          "SYSTEM",

          "spiral | rings | rose | spiro | "
          "liss | star | square | ripple"
        );

      } else if (command=="MIC") {

        eventLog(

          "MIC",

          microphoneReady.load() ?

          "I2S ready" :

          "I2S unavailable"
        );

        eventLog(

          "MIC",

          validAudioNow() ?

          "Estimated SPL="+

          String(

            soundDbX100.load()/100.0f,

            2

          )+" dB" :

          "No valid audio"
        );

        eventLog(

          "AMBIENT",

          String(

            ambientLevelName(

              effectiveAmbientLevel()
            )
          )+

          " | Speed factor="+

          String(

            ambientSpeedMultiplier(),

            2
          )
        );

      } else if (command=="AMBIENT ON") {

        ambientEnabled.store(true);

        if (!busy()) {

          saveAmbientSettings();
        }

        eventLog(

          "AMBIENT",

          "Enabled"
        );

      } else if (command=="AMBIENT OFF") {

        ambientEnabled.store(false);

        setAmbientLevel(1);

        if (!busy()) {

          saveAmbientSettings();
        }

        eventLog(

          "AMBIENT",

          "Disabled"
        );

      } else if (command.length()) {

        eventLog(

          "SERIAL",

          "POSITION | HOME | PAUSE | RESUME | "
          "STOP | PATTERNS | MIC | AMBIENT ON | "
          "AMBIENT OFF"
        );
      }

      command = "";

    } else if (command.length()<80) {

      command += c;
    }
  }
}

// =====================================================
// HTTP ROUTES
// =====================================================

void initializeServer() {

  const char* headers[] = {

    "Origin",

    "Content-Type",

    "Access-Control-Request-Method",

    "Access-Control-Request-Private-Network"
  };

  server.collectHeaders(

    headers,

    4
  );

  server.on(

    "/",

    HTTP_GET,

    [](){

      server.send_P(

        200,

        "text/html",

        LOCAL_PAGE
      );
    }
  );

  server.on(

    "/calibration",

    HTTP_GET,

    [](){

      server.send_P(

        200,

        "text/html",

        LOCAL_PAGE
      );
    }
  );

  server.on(

    "/api/status",

    HTTP_GET,

    handleStatus
  );

  server.on(

    "/api/diagnostics",

    HTTP_GET,

    handleStatus
  );

  server.on(

    "/api/ambient",

    HTTP_GET,

    handleAmbientStatus
  );

  server.on(

    "/api/ambient",

    HTTP_POST,

    handleAmbientControl
  );

  server.on(

    "/api/ambient/save",

    HTTP_POST,

    handleAmbientSave
  );

  server.on(

    "/api/set-reference",

    HTTP_POST,

    handleSetReference
  );

  server.on(

    "/api/recover-reference",

    HTTP_POST,

    handleRecoverReference
  );

  server.on(

    "/api/set-home",

    HTTP_POST,

    handleSetHome
  );

  server.on(

    "/api/draw",

    HTTP_POST,

    handleDraw
  );

  server.on(

    "/api/home",

    HTTP_POST,

    handleHome
  );

  server.on(

    "/api/jog",

    HTTP_POST,

    handleJog
  );

  server.on(

    "/api/pause",

    HTTP_POST,

    handlePause
  );

  server.on(

    "/api/resume",

    HTTP_POST,

    handleResume
  );

  server.on(

    "/api/stop",

    HTTP_POST,

    handleStop
  );

  server.on(

    "/api/led",

    HTTP_POST,

    handleLED
  );

  server.on(

    "/api/test-circle",

    HTTP_POST,

    [](){

      runTest("circle");
    }
  );

  server.on(

    "/api/approve-circle",

    HTTP_POST,

    [](){

      approveTest("circle");
    }
  );

  server.on(

    "/api/test-radial",

    HTTP_POST,

    [](){

      runTest("radial");
    }
  );

  server.on(

    "/api/approve-radial",

    HTTP_POST,

    [](){

      approveTest("radial");
    }
  );

  server.on(

    "/api/test-spiral",

    HTTP_POST,

    [](){

      runTest("test-spiral");
    }
  );

  server.on(

    "/api/approve-spiral",

    HTTP_POST,

    [](){

      approveTest("test-spiral");
    }
  );

  server.on(

    "/api/smooth",

    HTTP_POST,

    [](){

      websiteActivity();

      if (busy()) {

        reject(

          409,

          "Finish current drawing before smoothing"
        );

        return;
      }

      reject(

        422,

        "Independent smoothing not implemented"
      );
    }
  );

  server.on(

    "/api/patterns",

    HTTP_GET,

    [](){

      JsonDocument doc;

      doc["success"] = true;

      JsonArray patterns =

        doc["patterns"]

        .to<JsonArray>();

      const char* ids[] = {

        "spiral",

        "rings",

        "rose",

        "spiro",

        "liss",

        "star",

        "square",

        "ripple"
      };

      for (int i=0;i<8;i++) {

        JsonObject item =

          patterns.add<JsonObject>();

        item["id"] =
          ids[i];

        item["name"] =

          patternName(

            String(ids[i])
          );

        item["available"] =
          true;
      }

      String output;

      serializeJson(

        doc,

        output
      );

      sendJSON(

        200,

        output
      );
    }
  );

  server.on(

    "/favicon.ico",

    HTTP_GET,

    [](){

      server.send(204);
    }
  );

  server.onNotFound(

    [](){

      if (

        server.method()==

        HTTP_OPTIONS

      ) {

        sendJSON(204,"");

      } else {

        reject(

          404,

          "Unknown endpoint"
        );
      }
    }
  );
}

// =====================================================
// SETUP
// =====================================================

void setup() {

  // ---------- Motor GPIO ----------------------------

  pinMode(S1,OUTPUT);
  pinMode(D1,OUTPUT);

  pinMode(S2,OUTPUT);
  pinMode(D2,OUTPUT);

  digitalWrite(S1,LOW);
  digitalWrite(S2,LOW);

  digitalWrite(D1,LOW);
  digitalWrite(D2,LOW);

  // ---------- Serial --------------------------------

  Serial.begin(115200);

  delay(1200);

  Serial.println();

  Serial.println(
    "=============================="
  );

  Serial.println(
    "STILL ROBOTIC ZEN GARDEN"
  );

  Serial.println(
    "FIRMWARE 5.4.0"
  );

  Serial.println(
    "AMBIENT INTELLIGENCE"
  );

  Serial.println(
    "EIGHT PATTERN CONTROLLER"
  );

  Serial.println(
    "=============================="
  );

  // ---------- LCD -----------------------------------

  Wire.begin(9,10);

  lcd.init();

  lcd.backlight();

  display(

    "Still Garden",

    "Initializing"
  );

  eventLog(

    "HW",

    "LCD initialized"
  );

  // ---------- RGBW LED ------------------------------

  strip.begin();

  strip.setBrightness(
    LED_LIMIT
  );

  strip.fill(

    strip.Color(

      233,

      184,

      107,

      0
    )
  );

  strip.show();

  eventLog(

    "HW",

    "RGBW LED initialized"
  );

  eventLog(

    "LED",

    "Hardware brightness ceiling: 25/255"
  );

  // ---------- Restore persistent state --------------

  restorePosition();

  restoreAmbientSettings();

  // ---------- Motor timer ---------------------------

  esp_timer_create_args_t args = {};

  args.callback =
    motorTick;

  args.dispatch_method =
    ESP_TIMER_TASK;

  args.name =
    "still_dda";

  args.skip_unhandled_events =
    true;

  if (

    esp_timer_create(

      &args,

      &motorTimer

    )==ESP_OK

  ) {

    timerReady =

      esp_timer_start_periodic(

        motorTimer,

        TIMER_US

      )==ESP_OK;
  }

  eventLog(

    timerReady ?

    "HW" :

    "ERROR",

    timerReady ?

    "DDA motor controller ready" :

    "Motor timer failed"
  );

  // ---------- Microphone ----------------------------

  initializeMicrophone();

  // ---------- System configuration -----------------

  eventLog(

    "TRANSMISSION",

    "All pulleys: 20 teeth"
  );

  eventLog(

    "TRANSMISSION",

    "M1=1:1 | M2=1:1"
  );

  eventLog(

    "GEOMETRY",

    "L1=76.2 | L2=76.2 mm"
  );

  eventLog(

    "GEOMETRY",

    "Drawing radius: 20-130 mm"
  );

  eventLog(

    "MOTOR",

    "Nominal drawing speed: 5 RPM"
  );

  eventLog(

    "SYSTEM",

    "Eight patterns available"
  );

  eventLog(

    "SYSTEM",

    "Spiral | Rings | Rose | Spirograph"
  );

  eventLog(

    "SYSTEM",

    "Lissajous | Star | Square | Ripple"
  );

  // ---------- Network -------------------------------

  initializeServer();

  initializeWiFi();

  if (positionKnown) {

    eventLog(

      "SYSTEM",

      "Stored position restored"
    );

  } else {

    eventLog(

      "SYSTEM",

      "Physical reference verification required"
    );
  }

  eventLog(

    "SYSTEM",

    "Initialization complete"
  );
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  reportMotionEvents();

  reportDrawingMilestones();

  reportAmbientEvents();

  updateWiFi();

  checkWebsite();

  serialCommands();

  updateLED();

  updateLCD();

  delay(1);
}
