#include <ESP32Servo.h>
#include <driver/i2s.h>

Servo servo1;
Servo servo2;

const int SERVO1_PIN = 25;  // GPIO pin for left ear servo signal wire
const int SERVO2_PIN = 26;  // GPIO pin for right ear servo signal wire

const int LED1_PIN = 16;    // GPIO pin for left eye LED
const int LED2_PIN = 17;    // GPIO pin for right eye LED

// ─── INMP441 I2S mic pins ─────────────────────────────────────
const int I2S_SCK = 33;     // INMP441 SCK/BCLK
const int I2S_WS  = 27;     // INMP441 WS/LRCLK
const int I2S_SD  = 32;     // INMP441 SD/DOUT

// ─── Sound detection thresholds ──────────────────────────────
const int QUIET_THRESHOLD = 1000;          // Normal sound trigger, above TV/background range
const int LOUD_THRESHOLD = 1800;           // Strong sound trigger
const int SOUND_RESET_THRESHOLD = 250;     // RMS must drop below this before another normal trigger

const int SAMPLE_COUNT = 512;              // Number of I2S samples per read
const int SOUND_COOLDOWN = 3000;           // Minimum time between normal sound triggers

const int MUSIC_SILENCE = 5000;            // Silence this long ends music mode
const int MUSIC_ROUTINE_INTERVAL = 5000;   // How often Haro performs during music mode
const unsigned long MUSIC_LISTEN_AFTER_SOUND = 8000; // Listen for rhythm after quiet/loud action

const unsigned long MIC_LOCKOUT_AFTER_ACTION = 15000; // Used by idle routines

// servo controls

const int OPEN_POS   = 20;  // Servo angle when ear is fully open (lower = more open)
const int CLOSED_POS = 96;  // Servo angle when ear is fully closed (higher = more closed)
const int HALF_POS   = 60;  // Servo angle for half-raised position used in wiggle and listen routines

//LED controls

const int LED_DIM_BRIGHTNESS     = 10;  // LED brightness when ears are closed (0-255)
const int LED_PREWARM_BRIGHTNESS = 51;  // LED brightness during prewarm before movement (0-255)
const int LED_FULL_BRIGHTNESS    = 255; // LED brightness when ears are fully open (0-255)
const int LED_PREWARM_DELAY      = 500; // How long LEDs prewarm before ear movement begins (ms)
const int LED_LISTENING_BRIGHTNESS = 190; // 3/4 brightness while listening for rhythm
const unsigned long EYE_STAGGER_DELAY = 20; // Small offset between left/right eye fades

// Eased open/close speeds
const int OPEN_EASE_DELAY  = 10; // Delay per step when opening (ms) — bigger = slower open
const int CLOSE_EASE_DELAY = 5;  // Delay per step when closing (ms) — bigger = slower close

// Six-seven wiggle mode
const int WIGGLE_OFFSET       = 15;   // How many degrees each ear swings away from centre
const int WIGGLE_REPEAT       = 2;    // How many times the wiggle repeats
const int WIGGLE_STEP         = 2;    // Degrees per step during wiggle movement
const int WIGGLE_STEP_DELAY   = 5;    // Delay per step during wiggle (ms)
const int WIGGLE_PAUSE        = 150;  // Pause between each wiggle swing (ms)
const int WIGGLE_CENTER_DELAY = 25;   // Delay per step when ears ease back to centre after wiggle (ms)
const int WIGGLE_END_HOLD     = 1500; // How long ears hold at centre after wiggle before closing (ms)

const int TO_HALF_STEP_DELAY = 15; // Delay per step when moving ears to half position before wiggle (ms)

const int STAY_OPEN_DELAY = 2000; // How long ears stay fully open before a routine begins (ms)

// Single ear rise
const int SINGLE_EAR_OPEN_DELAY    = 1000; // How long a single ear stays raised before dropping (ms)
const int SINGLE_EAR_BETWEEN_DELAY = 500;  // Pause between left ear finishing and right ear starting (ms)

// Listen mode
const int LISTEN_HOLD = 2000; // How long the ear stays raised while listening (ms)

// Rhythmic music detection 
const int BEAT_ABOVE_AVERAGE = 250;         // Beat must jump this much above recent average RMS
const float BACKGROUND_SMOOTHING = 0.05;   // Lower = slower average, higher = faster average
const int BEAT_LOW_READS_TARGET = 4;       // Expected lower readings between beats
const int BEAT_LOW_READS_TOLERANCE = 2;    // Allows 2-6 lower readings
const int BEATS_TO_MUSIC_MODE = 6;         // How many rhythmic beats start music mode
const int BEAT_TIMEOUT = 2500;             // Reset pattern if next beat takes too long

// Skeptical mode
const int SKEPTICAL_HOLD = 800; // How long each ear holds position before swapping (ms)

// Drowsy mode
const int DROWSY_HALF_DELAY   = 60; // Delay per step drooping to half position (ms)
const int DROWSY_CLOSED_DELAY = 80; // Delay per step drooping from half to closed (ms)

// Weighted random pause between idle routines
const int SHORT_DELAY_MIN = 30000;
const int SHORT_DELAY_MAX = 60000;
const int LONG_DELAY_MIN  = 60000;
const int LONG_DELAY_MAX  = 120000;

// ─── State tracking ──────────────────────────────────────────
unsigned long lastSoundTrigger = 0;
unsigned long lastSoundHeard = 0;
unsigned long lastMusicRoutine = 0;
unsigned long ignoreMicUntil = 0;
unsigned long musicListenUntil = 0;

//LED eyes
int currentEyeBrightnessLeft = LED_DIM_BRIGHTNESS;
int currentEyeBrightnessRight = LED_DIM_BRIGHTNESS;
unsigned long lastLeftEyeStep = 0;
unsigned long lastRightEyeStep = 0;

bool inMusicMode = false;
bool soundTriggerArmed = true;
bool wasMusicListenActive = false;
bool routineActive = false;

// Rhythmic music detection state
int rhythmicBeatCount = 0;
int lowReadCount = 0;
bool readyForNextBeat = true;
unsigned long lastBeatTime = 0;
float backgroundRMS = 0;


// ─── I2S setup ───────────────────────────────────────────────

void setupMic() {
  i2s_config_t i2s_config = {
    .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate          = 16000,
    .bits_per_sample      = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format       = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count        = 4,
    .dma_buf_len          = 256,
    .use_apll             = false,
    .tx_desc_auto_clear   = false,
    .fixed_mclk           = 0
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num   = I2S_SCK,
    .ws_io_num    = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num  = I2S_SD
  };

  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_start(I2S_NUM_0);
}

// ─── Read RMS from mic ────────────────────────────────────────

int readRMS() {
  int32_t samples[SAMPLE_COUNT];
  size_t bytesRead = 0;

  i2s_read(I2S_NUM_0, samples, sizeof(samples), &bytesRead, pdMS_TO_TICKS(100));

  int samplesRead = bytesRead / sizeof(int32_t);
  if (samplesRead == 0) return 0;

  long long sumSquares = 0;
  for (int i = 0; i < samplesRead; i++) {
    int32_t sample = samples[i] >> 13;
    sumSquares += (long long)sample * sample;
  }

  return (int)sqrt((double)sumSquares / samplesRead);
}

// ─── LED helpers ─────────────────────────────────────────────

void updateLEDs(int earPos) {
  if (routineActive) {
    setLEDsBrightness(LED_FULL_BRIGHTNESS);
    return;
  }

  int brightness = map(earPos, CLOSED_POS, OPEN_POS, LED_DIM_BRIGHTNESS, LED_FULL_BRIGHTNESS);
  brightness = constrain(brightness, LED_DIM_BRIGHTNESS, LED_FULL_BRIGHTNESS);
  analogWrite(LED1_PIN, brightness);
  analogWrite(LED2_PIN, brightness);
}

void updateLEDsSplit(int pos1, int pos2) {
  if (routineActive) {
    setLEDsBrightness(LED_FULL_BRIGHTNESS);
    return;
  }

  int led1Brightness = map(pos1, CLOSED_POS, OPEN_POS, LED_DIM_BRIGHTNESS, LED_FULL_BRIGHTNESS);
  int led2Brightness = map(pos2, CLOSED_POS, OPEN_POS, LED_DIM_BRIGHTNESS, LED_FULL_BRIGHTNESS);
  led1Brightness = constrain(led1Brightness, LED_DIM_BRIGHTNESS, LED_FULL_BRIGHTNESS);
  led2Brightness = constrain(led2Brightness, LED_DIM_BRIGHTNESS, LED_FULL_BRIGHTNESS);
  analogWrite(LED1_PIN, led1Brightness);
  analogWrite(LED2_PIN, led2Brightness);
}

void setLEDsBrightness(int brightness) {
  brightness = constrain(brightness, 0, 255);
  currentEyeBrightnessLeft = brightness;
  currentEyeBrightnessRight = brightness;
  analogWrite(LED1_PIN, brightness);
  analogWrite(LED2_PIN, brightness);
}

void moveOneEyeToward(int pin, int &currentBrightness, int targetBrightness, int stepSize) {
  if (currentBrightness < targetBrightness) {
    currentBrightness += stepSize;
    if (currentBrightness > targetBrightness) {
      currentBrightness = targetBrightness;
    }
  } else if (currentBrightness > targetBrightness) {
    currentBrightness -= stepSize;
    if (currentBrightness < targetBrightness) {
      currentBrightness = targetBrightness;
    }
  }

  analogWrite(pin, currentBrightness);
}

void moveEyesTowardStaggered(int targetBrightness, int stepSize) {
  targetBrightness = constrain(targetBrightness, 0, 255);
  unsigned long now = millis();

  if (now - lastLeftEyeStep >= 30) {
    moveOneEyeToward(LED1_PIN, currentEyeBrightnessLeft, targetBrightness, stepSize);
    lastLeftEyeStep = now;
  }

  if (now - lastRightEyeStep >= 30 + EYE_STAGGER_DELAY) {
    moveOneEyeToward(LED2_PIN, currentEyeBrightnessRight, targetBrightness, stepSize);
    lastRightEyeStep = now;
  }
}

void prewarmLEDs() {
  if (routineActive) {
    setLEDsBrightness(LED_FULL_BRIGHTNESS);
    return;
  }

  int steps = 30;
  for (int i = 0; i <= steps; i++) {
    int brightness = map(i, 0, steps, LED_DIM_BRIGHTNESS, LED_PREWARM_BRIGHTNESS);
    setLEDsBrightness(brightness);
    delay(LED_PREWARM_DELAY / steps);
  }
}

void dimLEDs() {
  if (routineActive) {
    setLEDsBrightness(LED_FULL_BRIGHTNESS);
    return;
  }

  int steps = 30;
  for (int i = 0; i <= steps; i++) {
    int brightness = map(i, 0, steps, LED_PREWARM_BRIGHTNESS, LED_DIM_BRIGHTNESS);
    setLEDsBrightness(brightness);
    delay(LED_PREWARM_DELAY / steps);
  }
}

void writeEars(int pos) {
  servo1.write(pos);
  servo2.write(pos);
  updateLEDs(pos);
}

void writeEarsSplit(int pos1, int pos2) {
  servo1.write(pos1);
  servo2.write(pos2);
  updateLEDsSplit(pos1, pos2);
}

// ─── Easing ──────────────────────────────────────────────────

float easeInOut(float t) {
  return t * t * (3.0 - 2.0 * t);
}

// ─── Core moves ──────────────────────────────────────────────

void openEars() {
  prewarmLEDs();
  int steps = abs(OPEN_POS - CLOSED_POS);
  for (int i = 0; i <= steps; i += 3) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = CLOSED_POS + (int)(eased * (OPEN_POS - CLOSED_POS));
    writeEars(pos);
    delay(OPEN_EASE_DELAY);
  }
  writeEars(OPEN_POS);
}

void closeEars() {
  dimLEDs();
  int startPos = servo1.read();
  if (startPos >= CLOSED_POS) {
    writeEars(CLOSED_POS);
    return;
  }
  int steps = abs(CLOSED_POS - startPos);
  for (int i = 0; i <= steps; i += 2) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = startPos + (int)(eased * (CLOSED_POS - startPos));
    writeEars(pos);
    delay(CLOSE_EASE_DELAY);
  }
  writeEars(CLOSED_POS);
}

void moveBothSmooth(int startPos, int endPos, int stepDelay) {
  const int MOVE_BOTH_STEP = 3;
  if (startPos < endPos) {
    for (int pos = startPos; pos <= endPos; pos += MOVE_BOTH_STEP) {
      writeEars(pos);
      delay(stepDelay);
    }
  } else {
    for (int pos = startPos; pos >= endPos; pos -= MOVE_BOTH_STEP) {
      writeEars(pos);
      delay(stepDelay);
    }
  }
  writeEars(endPos);
}

void moveSplitToCenterSmooth(int current1, int current2) {
  int steps = max(abs(current1 - HALF_POS), abs(current2 - HALF_POS));
  if (steps == 0) return;
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos1 = current1 + (int)(eased * (HALF_POS - current1));
    int pos2 = current2 + (int)(eased * (HALF_POS - current2));
    writeEarsSplit(pos1, pos2);
    delay(WIGGLE_CENTER_DELAY);
  }
}

void startupSixSevenWiggleOnce() {
  int lastPos1 = HALF_POS;
  int lastPos2 = HALF_POS;

  moveBothSmooth(OPEN_POS, HALF_POS, TO_HALF_STEP_DELAY);
  delay(250);

  for (int offset = 0; offset <= WIGGLE_OFFSET; offset += WIGGLE_STEP) {
    lastPos1 = HALF_POS - offset;
    lastPos2 = HALF_POS + offset;
    writeEarsSplit(lastPos1, lastPos2);
    delay(WIGGLE_STEP_DELAY);
  }

  delay(WIGGLE_PAUSE);

  for (int offset = WIGGLE_OFFSET; offset >= -WIGGLE_OFFSET; offset -= WIGGLE_STEP) {
    lastPos1 = HALF_POS - offset;
    lastPos2 = HALF_POS + offset;
    writeEarsSplit(lastPos1, lastPos2);
    delay(WIGGLE_STEP_DELAY);
  }

  delay(WIGGLE_PAUSE);

  for (int offset = -WIGGLE_OFFSET; offset <= 0; offset += WIGGLE_STEP) {
    lastPos1 = HALF_POS - offset;
    lastPos2 = HALF_POS + offset;
    writeEarsSplit(lastPos1, lastPos2);
    delay(WIGGLE_STEP_DELAY);
  }

  moveSplitToCenterSmooth(lastPos1, lastPos2);
}

void startupRoutine() {
  routineActive = true;

  writeEars(CLOSED_POS);
  setLEDsBrightness(0);

  // Eyes fade in over 1 second.
  for (int brightness = 0; brightness <= LED_LISTENING_BRIGHTNESS; brightness += 5) {
    setLEDsBrightness(brightness);
    delay(25);
  }

  delay(500);

  // Ears rise halfway.
  moveBothSmooth(CLOSED_POS, HALF_POS, 12);
  delay(500);

  // Ears fully open.
  moveBothSmooth(HALF_POS, OPEN_POS, 10);
  setLEDsBrightness(LED_FULL_BRIGHTNESS);
  delay(500);

  // 6/7 wiggle once.
  startupSixSevenWiggleOnce();
  delay(500);

  // Left ear quick open.
  for (int pos = HALF_POS; pos >= OPEN_POS; pos -= 8) {
    writeEarsSplit(pos, HALF_POS);
    delay(10);
  }
  delay(500);

  // Return left ear to half.
  for (int pos = OPEN_POS; pos <= HALF_POS; pos += 8) {
    writeEarsSplit(pos, HALF_POS);
    delay(10);
  }
  writeEarsSplit(HALF_POS, HALF_POS);
  delay(250);

  // Right ear quick open.
  for (int pos = HALF_POS; pos >= OPEN_POS; pos -= 8) {
    writeEarsSplit(HALF_POS, pos);
    delay(10);
  }
  delay(500);

  // Return right ear to half.
  for (int pos = OPEN_POS; pos <= HALF_POS; pos += 8) {
    writeEarsSplit(HALF_POS, pos);
    delay(10);
  }
  writeEarsSplit(HALF_POS, HALF_POS);
  delay(250);

  // Close.
  moveBothSmooth(HALF_POS, CLOSED_POS, 8);
  delay(1000);

  // Enter idle/listening-ready state.
  routineActive = false;
  musicListenUntil = 0;
  lastSoundTrigger = millis();
  ignoreMicUntil = millis() + 2000;
  setLEDsBrightness(LED_DIM_BRIGHTNESS);

  Serial.println("Startup complete. Haro ready.");
}

// ─── Timing ──────────────────────────────────────────────────

void weightedRandomDelay() {
  int chance = random(1, 101);
  long waitTime;
  if (chance <= 75) {
    waitTime = random(SHORT_DELAY_MIN, SHORT_DELAY_MAX + 1);
  } else {
    waitTime = random(LONG_DELAY_MIN, LONG_DELAY_MAX + 1);
  }
  Serial.print("Waiting ");
  Serial.print(waitTime / 1000.0);
  Serial.println(" seconds");
  delay(waitTime);
}

// ─── Routines ────────────────────────────────────────────────

void sixSevenMode() {
  Serial.println("Routine: sixSevenMode");
  moveBothSmooth(OPEN_POS, HALF_POS, TO_HALF_STEP_DELAY);
  delay(1250);

  int lastPos1 = HALF_POS;
  int lastPos2 = HALF_POS;

  for (int offset = 0; offset <= WIGGLE_OFFSET; offset += WIGGLE_STEP) {
    lastPos1 = HALF_POS - offset;
    lastPos2 = HALF_POS + offset;
    writeEarsSplit(lastPos1, lastPos2);
    delay(WIGGLE_STEP_DELAY);
  }

  for (int repeat = 0; repeat < WIGGLE_REPEAT; repeat++) {
    delay(WIGGLE_PAUSE);
    for (int offset = WIGGLE_OFFSET; offset >= -WIGGLE_OFFSET; offset -= WIGGLE_STEP) {
      lastPos1 = HALF_POS - offset;
      lastPos2 = HALF_POS + offset;
      writeEarsSplit(lastPos1, lastPos2);
      delay(WIGGLE_STEP_DELAY);
    }
    delay(WIGGLE_PAUSE);
    for (int offset = -WIGGLE_OFFSET; offset <= WIGGLE_OFFSET; offset += WIGGLE_STEP) {
      lastPos1 = HALF_POS - offset;
      lastPos2 = HALF_POS + offset;
      writeEarsSplit(lastPos1, lastPos2);
      delay(WIGGLE_STEP_DELAY);
    }
  }

  moveSplitToCenterSmooth(lastPos1, lastPos2);
  delay(WIGGLE_END_HOLD);
  closeEars();
}

void singleEarRiseSet() {
  Serial.println("Routine: singleEarRiseSet");

  // Left ear rises, right stays closed
  prewarmLEDs();
  int steps = abs(OPEN_POS - CLOSED_POS);
  for (int i = 0; i <= steps; i += 3) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = CLOSED_POS + (int)(eased * (OPEN_POS - CLOSED_POS));
    writeEarsSplit(pos, CLOSED_POS);
    delay(OPEN_EASE_DELAY);
  }
  writeEarsSplit(OPEN_POS, CLOSED_POS);
  delay(SINGLE_EAR_OPEN_DELAY);

  // Left ear drops, right stays closed
  dimLEDs();
  for (int i = 0; i <= steps; i += 2) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = OPEN_POS + (int)(eased * (CLOSED_POS - OPEN_POS));
    writeEarsSplit(pos, CLOSED_POS);
    delay(CLOSE_EASE_DELAY);
  }
  writeEarsSplit(CLOSED_POS, CLOSED_POS);
  delay(SINGLE_EAR_BETWEEN_DELAY);

  // Right ear rises, left stays closed
  prewarmLEDs();
  for (int i = 0; i <= steps; i += 3) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = CLOSED_POS + (int)(eased * (OPEN_POS - CLOSED_POS));
    writeEarsSplit(CLOSED_POS, pos);
    delay(OPEN_EASE_DELAY);
  }
  writeEarsSplit(CLOSED_POS, OPEN_POS);
  delay(SINGLE_EAR_OPEN_DELAY);

  // Right ear drops, left stays closed
  dimLEDs();
  for (int i = 0; i <= steps; i += 2) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = OPEN_POS + (int)(eased * (CLOSED_POS - OPEN_POS));
    writeEarsSplit(CLOSED_POS, pos);
    delay(CLOSE_EASE_DELAY);
  }
  writeEarsSplit(CLOSED_POS, CLOSED_POS);
  delay(SINGLE_EAR_BETWEEN_DELAY);
}

void listenLeft() {
  Serial.println("Routine: listenLeft");
  prewarmLEDs();
  moveBothSmooth(CLOSED_POS, HALF_POS, OPEN_EASE_DELAY);
  delay(300);
  int steps = abs(OPEN_POS - HALF_POS);
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = HALF_POS + (int)(eased * (OPEN_POS - HALF_POS));
    writeEarsSplit(pos, HALF_POS);
    delay(OPEN_EASE_DELAY);
  }
  delay(LISTEN_HOLD);
  dimLEDs();
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = OPEN_POS + (int)(eased * (HALF_POS - OPEN_POS));
    writeEarsSplit(pos, HALF_POS);
    delay(CLOSE_EASE_DELAY);
  }
  delay(300);
  moveBothSmooth(HALF_POS, CLOSED_POS, CLOSE_EASE_DELAY);
}

void listenRight() {
  Serial.println("Routine: listenRight");
  prewarmLEDs();
  moveBothSmooth(CLOSED_POS, HALF_POS, OPEN_EASE_DELAY);
  delay(300);
  int steps = abs(OPEN_POS - HALF_POS);
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = HALF_POS + (int)(eased * (OPEN_POS - HALF_POS));
    writeEarsSplit(HALF_POS, pos);
    delay(OPEN_EASE_DELAY);
  }
  delay(LISTEN_HOLD);
  dimLEDs();
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = OPEN_POS + (int)(eased * (HALF_POS - OPEN_POS));
    writeEarsSplit(HALF_POS, pos);
    delay(CLOSE_EASE_DELAY);
  }
  delay(300);
  moveBothSmooth(HALF_POS, CLOSED_POS, CLOSE_EASE_DELAY);
}

void skeptical() {
  Serial.println("Routine: skeptical");
  prewarmLEDs();
  int steps = abs(OPEN_POS - CLOSED_POS);
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = CLOSED_POS + (int)(eased * (OPEN_POS - CLOSED_POS));
    writeEarsSplit(pos, CLOSED_POS);
    delay(OPEN_EASE_DELAY);
  }
  delay(SKEPTICAL_HOLD);
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int leftPos  = OPEN_POS   + (int)(eased * (CLOSED_POS - OPEN_POS));
    int rightPos = CLOSED_POS + (int)(eased * (OPEN_POS - CLOSED_POS));
    writeEarsSplit(leftPos, rightPos);
    delay(OPEN_EASE_DELAY);
  }
  delay(SKEPTICAL_HOLD);
  dimLEDs();
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    float eased = easeInOut(t);
    int pos = OPEN_POS + (int)(eased * (CLOSED_POS - OPEN_POS));
    writeEarsSplit(CLOSED_POS, pos);
    delay(CLOSE_EASE_DELAY);
  }
}

void drowsy() {
  Serial.println("Routine: drowsy");
  dimLEDs();
  moveBothSmooth(OPEN_POS, HALF_POS, DROWSY_HALF_DELAY);
  delay(1500);
  moveBothSmooth(HALF_POS, CLOSED_POS, DROWSY_CLOSED_DELAY);
}

// ─── Music mode ──────────────────────────────────────────────

void runMusicRoutine() {
  Serial.println("Music mode routine");

  routineActive = true;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  if (random(0, 2) == 0) {
    openEars();
    delay(500);
    sixSevenMode();
  } else {
    singleEarRiseSet();
  }

  routineActive = false;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  lastMusicRoutine = millis();
}

void resetBeatPattern() {
  rhythmicBeatCount = 0;
  lowReadCount = 0;
  readyForNextBeat = true;
  lastBeatTime = 0;
}
void trackRhythmicMusic(int rms, unsigned long now) {
  if (backgroundRMS == 0) {
    backgroundRMS = rms;
  }

  bool isDynamicBeat =
    rms > 900 &&
    rms > (backgroundRMS * 3.0) &&
    rms > (backgroundRMS + BEAT_ABOVE_AVERAGE);

  float lowBeatLimit = backgroundRMS + 80.0;
  if (lowBeatLimit < 350.0) {
    lowBeatLimit = 350.0;
  }

  bool isLowBetweenBeats = rms < lowBeatLimit;

  if (isDynamicBeat) {
    Serial.print("Dynamic beat candidate, RMS: ");
    Serial.print(rms);
    Serial.print(", avg: ");
    Serial.println(backgroundRMS);
  }

  if (!isDynamicBeat) {
    backgroundRMS = (backgroundRMS * (1.0 - BACKGROUND_SMOOTHING)) + (rms * BACKGROUND_SMOOTHING);
  }

    // While already in music mode, only clear the silence timer on real beat spikes.
  if (inMusicMode) {
    if (isDynamicBeat) {
      lastSoundHeard = now;
    }

    if ((now - lastSoundHeard) > MUSIC_SILENCE) {
      inMusicMode = false;
      musicListenUntil = 0;
      resetBeatPattern();
      Serial.println("Music mode: OFF");
      closeEars();
    }

    return;
  }

  // If the rhythm stops for too long, start over.
  if (rhythmicBeatCount > 0 && (now - lastBeatTime) > BEAT_TIMEOUT) {
    Serial.println("Beat pattern reset: timeout");
    resetBeatPattern();
  }

  // Count low readings between beat spikes.
  if (isLowBetweenBeats) {
    if (!readyForNextBeat) {
      lowReadCount++;

      int minimumLowReads = BEAT_LOW_READS_TARGET - BEAT_LOW_READS_TOLERANCE;
      if (lowReadCount >= minimumLowReads) {
        readyForNextBeat = true;
      }
    }

    return;
  }

  // Ignore readings that are not enough above the recent average.
  if (!isDynamicBeat) {
    return;
  }

  // First beat starts the pattern.
  if (rhythmicBeatCount == 0) {
    rhythmicBeatCount = 1;
    lowReadCount = 0;
    readyForNextBeat = false;
    lastBeatTime = now;
    lastSoundHeard = now;

    Serial.print("Beat 1, RMS: ");
    Serial.print(rms);
    Serial.print(", avg: ");
    Serial.println(backgroundRMS);
    return;
  }

  // Do not count the same long spike more than once.
  if (!readyForNextBeat) {
    return;
  }

  int minimumLowReads = BEAT_LOW_READS_TARGET - BEAT_LOW_READS_TOLERANCE;
  int maximumLowReads = BEAT_LOW_READS_TARGET + BEAT_LOW_READS_TOLERANCE;

  if (lowReadCount >= minimumLowReads && lowReadCount <= maximumLowReads) {
    rhythmicBeatCount++;
    lastBeatTime = now;
    lastSoundHeard = now;

    Serial.print("Rhythmic beat count: ");
    Serial.print(rhythmicBeatCount);
    Serial.print(", RMS: ");
    Serial.print(rms);
    Serial.print(", avg: ");
    Serial.println(backgroundRMS);

    if (rhythmicBeatCount >= BEATS_TO_MUSIC_MODE) {
      inMusicMode = true;
      lastMusicRoutine = now;
      lastSoundHeard = now;
      resetBeatPattern();

      Serial.println("Music mode: ON (via dynamic RMS beat pattern)");
      return;
    }
  } else {
    Serial.println("Beat pattern reset: timing mismatch");
    rhythmicBeatCount = 1;
    lastBeatTime = now;
    lastSoundHeard = now;
  }

  lowReadCount = 0;
  readyForNextBeat = false;
}

void quietSoundResponse() {
  lastSoundTrigger = millis();
  Serial.println("Trigger: quiet sound");

  routineActive = true;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  // Single quiet response only, then listen briefly for rhythm/music.
  if (random(0, 2) == 0) {
    listenLeft();
  } else {
    listenRight();
  }

  routineActive = false;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  musicListenUntil = millis() + MUSIC_LISTEN_AFTER_SOUND;
  ignoreMicUntil = 0;
  soundTriggerArmed = false;

  Serial.println("Listening for rhythm after quiet sound");
}

void loudSoundResponse() {
  lastSoundTrigger = millis();
  Serial.println("Trigger: loud sound");

  routineActive = true;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  // Single loud response only, then listen briefly for rhythm/music.
  openEars();
  delay(STAY_OPEN_DELAY);
  closeEars();

  routineActive = false;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  musicListenUntil = millis() + MUSIC_LISTEN_AFTER_SOUND;
  ignoreMicUntil = 0;
  soundTriggerArmed = false;

  Serial.println("Listening for rhythm after loud sound");
}

// ─── Setup ───────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  randomSeed(micros());

  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);

  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);
  servo1.attach(SERVO1_PIN, 500, 2400);
  servo2.attach(SERVO2_PIN, 500, 2400);

  setupMic();

startupRoutine();


}

// ─── Loop ────────────────────────────────────────────────────

void loop() {
  int rms = readRMS();
  unsigned long now = millis();
  bool cooledDown = (now - lastSoundTrigger) > SOUND_COOLDOWN;
  bool musicListenActive = (now < musicListenUntil);
  bool micActive = (now > ignoreMicUntil) || musicListenActive;

  if (!routineActive) {
    if (musicListenActive && !inMusicMode) {
      moveEyesTowardStaggered(LED_LISTENING_BRIGHTNESS, 2);
    } else if (!inMusicMode) {
      moveEyesTowardStaggered(LED_DIM_BRIGHTNESS, 1);
    }
  }

  if (wasMusicListenActive && !musicListenActive && !inMusicMode) {
    soundTriggerArmed = false;
  }

  wasMusicListenActive = musicListenActive;

  // Print RMS every 500ms so serial monitor stays readable
  static unsigned long lastPrint = 0;
  if (now - lastPrint > 500) {
    Serial.print("RMS: ");
    Serial.print(rms);
    if (!micActive) Serial.print("  [mic locked]");
    Serial.println();
    lastPrint = now;
  }

  // ── Music mode tracking via RMS ──────────────────────────
    if (micActive || inMusicMode) {
    trackRhythmicMusic(rms, now);
  }

  // ── Music mode behaviour ─────────────────────────────────
  if (inMusicMode) {
    if ((now - lastMusicRoutine) > MUSIC_ROUTINE_INTERVAL) {
      runMusicRoutine();
    }
    return;
  }

    // Re-arm normal sound triggers only after the room gets quiet again.
  if (rms < SOUND_RESET_THRESHOLD) {
    soundTriggerArmed = true;
  }

  // Sound triggers only fire on a fresh rise above threshold.
  if (cooledDown && micActive && soundTriggerArmed && !musicListenActive) {
    if (rms > LOUD_THRESHOLD) {
      soundTriggerArmed = false;
      loudSoundResponse();
    } else if (rms > QUIET_THRESHOLD) {
      soundTriggerArmed = false;
      quietSoundResponse();
    }
  }

  // ── Idle behaviour ───────────────────────────────────────
if ((now - lastSoundTrigger) > LONG_DELAY_MAX && micActive && !musicListenActive) {
  lastSoundTrigger = millis();
  Serial.println("Idle routine");

  routineActive = true;
  setLEDsBrightness(LED_FULL_BRIGHTNESS);

  int routine = random(1, 101);
  if      (routine <= 30) { openEars(); delay(STAY_OPEN_DELAY); closeEars(); }
  else if (routine <= 55) { openEars(); delay(1000); sixSevenMode(); }
  else if (routine <= 70) { singleEarRiseSet(); }
  else if (routine <= 82) { listenLeft(); }
  else if (routine <= 94) { listenRight(); }
  else if (routine <= 99) { skeptical(); }
  else                    { openEars(); delay(STAY_OPEN_DELAY); drowsy(); }

  routineActive = false;
  setLEDsBrightness(LED_DIM_BRIGHTNESS);

  lastSoundTrigger = millis();
  ignoreMicUntil = millis() + MIC_LOCKOUT_AFTER_ACTION;
  weightedRandomDelay();
}

  delay(50);
}
