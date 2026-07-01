/*
 * ╔══════════════════════════════════════════════════════════════════╗
 * ║  SENTINEL — Realistic Traffic-Light FSM v1.0                     ║
 * ║  Board   : Arduino UNO R3 (ATmega328P)                           ║
 * ║  Author  : [Yousef Ali Aicha]  |  Portfolio Project              ║
 * ╚══════════════════════════════════════════════════════════════════╝
 *
 * Pin Assignments
 * ───────────────────────────────────────────────────────────────────
 * D2  ── Red Traffic LED
 * D3  ── Yellow Traffic LED
 * D4  ── Green Traffic LED
 * D5  ── Active Buzzer (Audio Alert Engine)
 * D6  ── TTP223 Touch Sensor Input (Pedestrian Cross Request)
 *
 * D7  ── 74HC595 Shift Register Clock (SRCLK)
 * D8  ── 74HC595 Storage Register Latch Clock (RCLK)
 * D9  ── 74HC595 Serial Data Input (SER)
 *
 * D10 ── 7-Segment Digit Line 4 (DIG4 - Ones Column)
 * D11 ── 7-Segment Digit Line 3 (DIG3 - Tens Column)
 * D12 ── 7-Segment Digit Line 2 (DIG2 - BURNED out, driven HIGH)
 * D13 ── 7-Segment Digit Line 1 (DIG1 - BURNED out, driven HIGH)
 *
 * A0  ── Light Dependent Resistor (LDR / Analog Input Voltage Divider)
 * A1  ── HC-SR04 Ultrasonic Trigger (TRIG / Pin 15 Digital Out)
 * A2  ── HC-SR04 Ultrasonic Echo (ECHO / Pin 16 Digital In)
 *
 * Power Notes
 * ───────────────────────────────────────────────────────────────────
 * 5V Rail     ──► LDR Voltage Divider, TTP223 VCC, HC-SR04 VCC, 74HC595 VCC
 * GND Rail    ──► Common Ground connection for all sub-modules
 * Pull-Down   ──► 1 kΩ Resistor bridging LDR Signal (A0) to Ground
 *
 * Communication Protocol (Serial Diagnostics @ 9600 Baud)
 * ───────────────────────────────────────────────────────────────────
 * Inbound commands (User keyboard input via Serial Monitor):
 * 'L' or 'l' ──► Force immediate LDR analog sweep and print light level
 * 'D' or 'd' ──► Print the absolute latest sonar distance log (cm)
 * 'S' or 's' ──► Stream diagnostic snapshot of the entire FSM engine state
 *
 * State Machine Overview (FSM States)
 * ───────────────────────────────────────────────────────────────────
 * STATE_RED     ── Traffic stopped. Multiplexed display counts down.
 * If Night Mode hits, triggers sonar vehicle check loop.
 * STATE_GREEN   ── Cross-traffic moves freely. Countdown display active.
 * STATE_YELLOW  ── Safe warning transition buffer. Strict fixed 5s clock.
 *
 * System Operation & Core Automation Logic
 * ───────────────────────────────────────────────────────────────────
 * 1. Asynchronous Multiplex Display:
 * Utilizes a non-blocking 2ms time-slice multiplexing algorithm. It
 * alternates segments through the 74HC595 data path onto DIG3 and 
 * DIG4 dynamically without using CPU-freezing delays.
 *
 * 2. Smart Night Intervention:
 * When the LDR reading falls below the dark threshold (50), the system
 * activates car detection. If a vehicle approaches the sonar sensor 
 * (≤ 20cm) and remains for 2 full seconds, the red light is cut short,
 * warns cross-traffic with an accelerated blink, and grants green.
 *
 * 3. Pedestrian Cross-Walk Preemption:
 * Pressing the touch sensor schedules a safe passage priority. If 
 * triggered when Red time is ≤ 15s, it enforces an instant 10s crossing
 * window synced perfectly to rhythmic active audio buzzer beeps.
 */


#define COMMON_CATHODE false // type of 4-digit 7-segment display

// ── PINS ──────────────────────────────────────────────────────────
#define PIN_RED         2
#define PIN_YELLOW      3
#define PIN_GREEN       4
#define PIN_BUZZ        5
#define PIN_TOUCH       6
#define PIN_SRCLK       7
#define PIN_RCLK        8
#define PIN_SER         9
#define PIN_DIGIT_L1   13   // driven HIGH since it's a two-digit counter
#define PIN_DIGIT_L2   12   // driven HIGH since it's a two-digit counter
#define PIN_DIGIT_L3   11   // tens digit
#define PIN_DIGIT_L4   10   // ones digit

#define PIN_LDR        A0   // light sensor
#define PIN_TRIG       15   // A1 as digital — HC-SR04 trigger
#define PIN_ECHO       16   // A2 as digital — HC-SR04 echo

// ── TIMING (milliseconds) ─────────────────────────────────────────
#define DURATION_RED            30000UL
#define DURATION_RED_NIGHT      25000UL
#define DURATION_GREEN          25000UL
#define DURATION_GREEN_NIGHT    10000UL
#define DURATION_YELLOW          5000UL
#define DURATION_PED            10000UL  
#define BLINK_WARN_MS            3000UL
#define DISPLAY_MUX_MS              2UL  // Non-blocking multiplex interval

// Night-mode detection
#define NIGHT_CHECK_AT_MS       15000UL  
#define NIGHT_CONFIRM_MS         2000UL  
#define NIGHT_BLINK_MS           2000UL  

// Sensor sample rates
#define LDR_SAMPLE_MS            500UL   
#define SONAR_POLL_MS            60UL   

// ── THRESHOLDS ────────────────────────────────────────────────────
#define LDR_NIGHT_THRESHOLD       50   // BELOW = night
#define CAR_DISTANCE_CM            20UL

// ── BLINK RATES ───────────────────────────────────────────────────
#define BLINK_RED_PERIOD          600UL
#define BLINK_GREEN_PERIOD        300UL
#define BLINK_NIGHT_WARN_PERIOD   200UL

// ── BUZZER ────────────────────────────────────────────────────────
#define BUZZ_PED_FREQ         880
#define BUZZ_PED_URGENT_FREQ 1050
#define BUZZ_GREEN_FREQ       660
#define BUZZ_BEEP_MS           80
#define BUZZ_GAP_MS            80
#define BUZZ_PED_INTERVAL     600UL
#define BUZZ_URGENT_INTERVAL  300UL

// ── FSM STATES ────────────────────────────────────────────────────
enum State { STATE_RED, STATE_GREEN, STATE_YELLOW };

enum NightSubState {
  NIGHT_IDLE,     
  NIGHT_POLLING,  
  NIGHT_WARNING,  
  NIGHT_DONE      
};

// ── SEGMENT MAP ───────────────────────────────────────────────────
const uint8_t segmentMap[10] = {
  0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110,
  0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01101111
};

// ── GLOBALS ───────────────────────────────────────────────────────
State         currentState      = STATE_RED;
unsigned long stateStartMs      = 0;
unsigned long stateDurationMs   = DURATION_RED;

// Pedestrian
bool          pedRequest        = false;
bool          pedActive         = false;
bool          pedUsedThisCycle  = false;
unsigned long pedStartMs       = 0;
unsigned long buzzCycleStart    = 0;
bool          greenBeepDone     = false;
bool          lastTouchState    = false;

// Night mode
bool          nightMode         = false;
bool          nightGreenActive  = false;
NightSubState nightSub          = NIGHT_IDLE;
unsigned long nightPollStartMs  = 0;   
unsigned long nightWarnStartMs  = 0;
unsigned long lastSonarMs       = 0;   
unsigned long lastSonarCm       = 999; 

// LDR
unsigned long lastLdrMs         = 0;
int           lastLdrAdc        = 1023;

// Display Multiplex Tracking
unsigned long lastMuxMs         = 0;
uint8_t       currentMuxDigit   = 0; 

const uint8_t digitPins[4] = {
  PIN_DIGIT_L1, PIN_DIGIT_L2, PIN_DIGIT_L3, PIN_DIGIT_L4
};

// ── SENSORS ───────────────────────────────────────────────────────

void updateNightMode(unsigned long now) {
  if (now - lastLdrMs < LDR_SAMPLE_MS) return;
  lastLdrMs = now;
  
  (void)analogRead(PIN_LDR);
  delayMicroseconds(100);
  lastLdrAdc = analogRead(PIN_LDR);
  nightMode  = (lastLdrAdc < LDR_NIGHT_THRESHOLD);
}

unsigned long readSonar(unsigned long now) {
  if (now - lastSonarMs < SONAR_POLL_MS) return lastSonarCm;
  lastSonarMs = now;

  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long dur = pulseIn(PIN_ECHO, HIGH, 20000UL); // Optimized timeout 
  lastSonarCm = (dur == 0) ? 999UL : (dur / 58UL);
  return lastSonarCm;
}

// ── SERIAL DIAGNOSTICS ────────────────────────────────────────────

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case 'L': case 'l':
      Serial.print(F("LDR ADC = ")); Serial.print(lastLdrAdc);
      Serial.print(F("  threshold = ")); Serial.print(LDR_NIGHT_THRESHOLD);
      Serial.println(nightMode ? F("  → NIGHT") : F("  → DAY"));
      break;
    case 'D': case 'd':
      Serial.print(F("Sonar last = ")); Serial.print(lastSonarCm);
      Serial.println(F(" cm"));
      break;
    case 'S': case 's': {
      const char* stName[] = {"RED","GREEN","YELLOW"};
      unsigned long el = millis() - stateStartMs;
      unsigned long rm = (el >= stateDurationMs) ? 0 : (stateDurationMs - el);
      Serial.print(F("State=")); Serial.print(stName[currentState]);
      Serial.print(F(" elapsed=")); Serial.print(el/1000);
      Serial.print(F("s remaining=")); Serial.print(rm/1000);
      Serial.print(F("s night=")); Serial.print(nightMode);
      Serial.print(F(" nightSub=")); Serial.print((int)nightSub);
      Serial.print(F(" pedActive=")); Serial.print(pedActive);
      Serial.print(F(" pedUsed=")); Serial.println(pedUsedThisCycle);
      break;
    }
  }
}

// ── NON-BLOCKING DISPLAY MULTIPLEXING ─────────────────────────────

void disableAllDigits() {
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(digitPins[i], COMMON_CATHODE ? HIGH : LOW);
  }
}

void shiftOut595(uint8_t data) {
  if (!COMMON_CATHODE) data = ~data;
  digitalWrite(PIN_RCLK, LOW);
  for (int8_t i = 7; i >= 0; i--) {
    digitalWrite(PIN_SRCLK, LOW);
    digitalWrite(PIN_SER, (data >> i) & 0x01);
    digitalWrite(PIN_SRCLK, HIGH);
  }
  digitalWrite(PIN_RCLK, HIGH);
}

// Updates display cleanly using modern slice-timing without using delay()
void updateDisplay(int num, unsigned long now) {
  if (now - lastMuxMs < DISPLAY_MUX_MS) return; 
  lastMuxMs = now;

  num = constrain(num, 0, 99);
  disableAllDigits();

  if (currentMuxDigit == 0) {
    // Render Tens Digit
    shiftOut595(segmentMap[num / 10]);
    digitalWrite(digitPins[2], COMMON_CATHODE ? LOW : HIGH);
    currentMuxDigit = 1;
  } else {
    // Render Ones Digit
    shiftOut595(segmentMap[num % 10]);
    digitalWrite(digitPins[3], COMMON_CATHODE ? LOW : HIGH);
    currentMuxDigit = 0;
  }
}

// ── LEDS ──────────────────────────────────────────────────────────

void setLights(bool r, bool y, bool g) {
  digitalWrite(PIN_RED,    r ? HIGH : LOW);
  digitalWrite(PIN_YELLOW, y ? HIGH : LOW);
  digitalWrite(PIN_GREEN,  g ? HIGH : LOW);
}

void blinkLED(uint8_t pin, unsigned long period) {
  digitalWrite(pin, ((millis() % period) < (period / 2)) ? HIGH : LOW);
}

// ── BUZZER ────────────────────────────────────────────────────────

void updateBuzzer(unsigned long now) {
  if (!pedActive) { 
    noTone(PIN_BUZZ); 
    return; 
  }
  
  unsigned long pedElapsed   = now - pedStartMs;
  unsigned long pedRemaining = (pedElapsed >= DURATION_PED) ? 0 : (DURATION_PED - pedElapsed);
  
  bool urgent   = (pedRemaining <= BLINK_WARN_MS);
  unsigned long interval = urgent ? BUZZ_URGENT_INTERVAL : BUZZ_PED_INTERVAL;
  int           freq     = urgent ? BUZZ_PED_URGENT_FREQ : BUZZ_PED_FREQ;
  unsigned long t        = (now - buzzCycleStart) % interval;

  if (urgent) {
    if (t < (unsigned long)BUZZ_BEEP_MS) {
      tone(PIN_BUZZ, freq);
    } else {
      noTone(PIN_BUZZ);
    }
  } else {
    if (t < (unsigned long)BUZZ_BEEP_MS) {
      tone(PIN_BUZZ, freq);
    } else if (t < (unsigned long)(BUZZ_BEEP_MS + BUZZ_GAP_MS)) {
      noTone(PIN_BUZZ);
    } else if (t < (unsigned long)(2 * BUZZ_BEEP_MS + BUZZ_GAP_MS)) {
      tone(PIN_BUZZ, freq);
    } else {
      noTone(PIN_BUZZ);
    }
  }
}

void doGreenConfirmBeep() {
  if (greenBeepDone) return;
  // Short blocking sequence safely isolated strictly during state context transitions
  tone(PIN_BUZZ, BUZZ_GREEN_FREQ, BUZZ_BEEP_MS);
  delay(BUZZ_BEEP_MS + BUZZ_GAP_MS);
  tone(PIN_BUZZ, BUZZ_GREEN_FREQ, BUZZ_BEEP_MS);
  delay(BUZZ_BEEP_MS);
  noTone(PIN_BUZZ);
  greenBeepDone = true;
}

// ── PEDESTRIAN INTERACTION ────────────────────────────────────────

void activatePed(unsigned long now) {
  unsigned long elapsed = now - stateStartMs;
  stateDurationMs  = elapsed + DURATION_PED;
  pedActive        = true;
  pedUsedThisCycle = true;
  pedStartMs       = now;
  buzzCycleStart   = now;
  pedRequest       = false;
  nightSub         = NIGHT_DONE;
  setLights(true, false, false);
  Serial.println(F("PED activated — RED ends in 10 s"));
}

// ── FSM TRANSITIONS ───────────────────────────────────────────────

void enterState(State newState, unsigned long now) {
  currentState     = newState;
  stateStartMs     = now;
  pedActive        = false;
  pedUsedThisCycle = false;
  nightSub         = NIGHT_IDLE;
  noTone(PIN_BUZZ);

  switch (newState) {
    case STATE_RED:
      stateDurationMs  = (nightMode && nightGreenActive) ? DURATION_RED_NIGHT : DURATION_RED;
      nightGreenActive = false;
      setLights(true, false, false);
      Serial.print(F("FSM → RED (")); Serial.print(stateDurationMs / 1000); Serial.println(F(" s)"));
      break;
    case STATE_GREEN:
      stateDurationMs  = nightGreenActive ? DURATION_GREEN_NIGHT : DURATION_GREEN;
      nightGreenActive = false;
      setLights(false, false, true);
      greenBeepDone = false;
      Serial.print(F("FSM → GREEN (")); Serial.print(stateDurationMs / 1000); Serial.println(F(" s)"));
      break;
    case STATE_YELLOW:
      stateDurationMs = DURATION_YELLOW;
      setLights(false, true, false);
      Serial.println(F("FSM → YELLOW (5 s)"));
      break;
  }
}

// ── SETUP ─────────────────────────────────────────────────────────

void setup() {
  Serial.begin(9600);

  pinMode(PIN_DIGIT_L1, OUTPUT); digitalWrite(PIN_DIGIT_L1, HIGH);
  pinMode(PIN_DIGIT_L2, OUTPUT); digitalWrite(PIN_DIGIT_L2, HIGH);
  pinMode(PIN_RED,    OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN,  OUTPUT);
  pinMode(PIN_BUZZ,   OUTPUT); noTone(PIN_BUZZ);
  pinMode(PIN_TOUCH,  INPUT);
  pinMode(PIN_SRCLK,  OUTPUT);
  pinMode(PIN_RCLK,   OUTPUT);
  pinMode(PIN_SER,    OUTPUT);
  pinMode(PIN_DIGIT_L3, OUTPUT);
  pinMode(PIN_DIGIT_L4, OUTPUT);
  disableAllDigits();

  pinMode(PIN_TRIG, OUTPUT); digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);

  // Quick Hardware Self-Test
  setLights(true, true, true);
  shiftOut595(0b01111111);
  digitalWrite(digitPins[2], COMMON_CATHODE ? LOW : HIGH);
  digitalWrite(digitPins[3], COMMON_CATHODE ? LOW : HIGH);
  tone(PIN_BUZZ, BUZZ_PED_FREQ, 200);
  delay(500);
  noTone(PIN_BUZZ);
  setLights(false, false, false);
  disableAllDigits();

  enterState(STATE_RED, millis());
  Serial.println(F("SENTINEL v1.0 Engine Live"));
}

// ── MAIN LOOP ─────────────────────────────────────────────────────

void loop() {
  unsigned long now       = millis();
  unsigned long elapsed   = now - stateStartMs;
  unsigned long remaining = (elapsed >= stateDurationMs) ? 0 : (stateDurationMs - elapsed);

  // 1. Run Core Sensors
  updateNightMode(now);
  handleSerial();

  // 2. Hardware Input Reading (Debounced Edge Check)
  bool touchNow = (digitalRead(PIN_TOUCH) == HIGH);
  if (touchNow && !lastTouchState) {
    if (currentState == STATE_RED) {
      if (pedUsedThisCycle) {
        Serial.println(F("Touch ignored — ped already used this cycle"));
      } else if (remaining <= 15000UL) {
        activatePed(now);
      } else {
        Serial.print(F("Touch ignored — ")); Serial.print(remaining / 1000); Serial.println(F(" s remaining (need ≤15)"));
      }
    } else if (!pedRequest && !pedUsedThisCycle) {
      pedRequest = true;
      Serial.println(F("Touch: PED queued for next RED"));
    }
  }
  lastTouchState = touchNow;

  // 3. Automated Night Mode Car Detection
  if (nightMode && currentState == STATE_RED && !pedActive && !pedUsedThisCycle) {
    switch (nightSub) {
      case NIGHT_IDLE:
        if (elapsed >= NIGHT_CHECK_AT_MS) {
          nightSub         = NIGHT_POLLING;
          nightPollStartMs = now;
          lastSonarMs      = 0; 
        }
        break;

      case NIGHT_POLLING: {
        unsigned long dist = readSonar(now);
        if (dist <= CAR_DISTANCE_CM) {
          if ((now - nightPollStartMs) >= NIGHT_CONFIRM_MS) {
            nightSub         = NIGHT_WARNING;
            nightWarnStartMs = now;
            Serial.println(F("Night: car confirmed → warning sequence"));
          }
        } else {
          nightPollStartMs = now; // Window reset
        }
        break;
      }

      case NIGHT_WARNING:
        blinkLED(PIN_RED, BLINK_NIGHT_WARN_PERIOD);
        if ((now - nightWarnStartMs) >= NIGHT_BLINK_MS) {
          nightGreenActive = true;
          enterState(STATE_GREEN, now);
          return;
        }
        break;

      case NIGHT_DONE:
        break;
    }
  }

  // 4. Actuators Management (Audio + Warning Blinks)
  if (currentState == STATE_GREEN) {
    doGreenConfirmBeep();
  }
  
  updateBuzzer(now);

  if (currentState == STATE_RED && pedActive) {
    if ((now - pedStartMs) >= DURATION_PED) {
      pedActive = false;
      noTone(PIN_BUZZ);
      setLights(true, false, false);
    }
  }

  if (nightSub != NIGHT_WARNING) {
    if (currentState == STATE_RED && !pedActive) {
      if (remaining <= BLINK_WARN_MS) blinkLED(PIN_RED, BLINK_RED_PERIOD);
      else digitalWrite(PIN_RED, HIGH);
    }
    if (currentState == STATE_GREEN) {
      if (remaining <= BLINK_WARN_MS) blinkLED(PIN_GREEN, BLINK_GREEN_PERIOD);
      else digitalWrite(PIN_GREEN, HIGH);
    }
  }

  // 5. Compute & Stream Displays (Completely Non-Blocking)
  int displaySec;
  if (currentState == STATE_RED && pedActive) {
    unsigned long pedLeft = (now - pedStartMs >= DURATION_PED) ? 0 : (DURATION_PED - (now - pedStartMs));
    displaySec = (int)(pedLeft / 1000UL);
  } else {
    displaySec = (int)(remaining / 1000UL);
  }
  
  updateDisplay(displaySec, now);

  // 6. Global Finite State Machine Management
  if (elapsed >= stateDurationMs) {
    switch (currentState) {
      case STATE_RED:
        nightSub = NIGHT_DONE;
        enterState(STATE_GREEN, now);
        break;
      case STATE_GREEN:
        enterState(STATE_YELLOW, now);
        break;
      case STATE_YELLOW:
        enterState(STATE_RED, now);
        break;
    }
    return;
  }

  // 7. Process Queued Tasks
  if (currentState == STATE_RED && pedRequest && !pedUsedThisCycle) {
    if (remaining <= 15000UL) {
      activatePed(now);
    }
  }
}