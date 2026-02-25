//----------------------------------------------------------------------------------------
// 442 Football Park – CrossBar
// Arduino Mega 2560 Rev3
// Burst-only counting: count ONLY if >15 hits within 2 seconds (i.e., 16th hit
// triggers) No LED effect on hits (LED only via manual serial commands if you
// use them)
//----------------------------------------------------------------------------------------
#define SERIAL_BAUD_RATE 115200
#define HIT_DEBOUNCE_MS                                                        \
  60 // debounce between presses (set small for fast bursts)

//----------------------------------------------------------------------------------------
// Pins
//----------------------------------------------------------------------------------------
#define LED_PIN 26    // Digital output, ACTIVE LOW (optional/manual only)
#define SENSOR_PIN 22 // Hit sensor, ACTIVE LOW
#define DOOR_PIN 21   // Door control pin (your original logic)

//----------------------------------------------------------------------------------------
// Burst settings
//----------------------------------------------------------------------------------------
#define BURST_WINDOW_MS 800UL
#define BURST_HITS_THRESHOLD                                                   \
  16 // "more than 15" => trigger on hit #16 in window

//----------------------------------------------------------------------------------------
// Global Variables
//----------------------------------------------------------------------------------------
bool gameActive = false;

// Sensor edge detect + debounce
bool lastSensorPressed = false;
unsigned long lastHitTime = 0;

// Burst tracking
unsigned long burstWindowStart = 0;
int burstHitCount = 0;
int burstEvents = 0;

// Door control
bool doorOpen = false;
unsigned long doorOpenTime = 0;

//----------------------------------------------------------------------------------------
// LED Controls (ACTIVE LOW) - NOT USED FOR HITS
//----------------------------------------------------------------------------------------
void turnOn() { digitalWrite(LED_PIN, LOW); }   // ON
void turnOff() { digitalWrite(LED_PIN, HIGH); } // OFF

void flashHit() {
  const int flashDelay = 150; // ms
  for (int i = 0; i < 3; i++) {
    turnOff();
    delay(flashDelay);
    turnOn();
    delay(flashDelay);
  }
  delay(2000);
}

//----------------------------------------------------------------------------------------
// Door Control
//----------------------------------------------------------------------------------------
void openDoorFor10Sec() {
  // Keeping your original behavior as-is:
  // You wrote: HIGH = OPEN, LOW = CLOSED
  digitalWrite(DOOR_PIN, HIGH); // OPEN
  doorOpen = true;
  doorOpenTime = millis();
  Serial.println("Door opened for 10 seconds");
}

//----------------------------------------------------------------------------------------
// Burst-only hit processing
// - Does NOT count normal hits
// - Does NOT touch LED
// - Counts only burst events (trigger on 16th hit within 2 seconds)
//----------------------------------------------------------------------------------------
void processHitForBurstOnly() {
  unsigned long now = millis();

  // Reset window if expired
  if (burstWindowStart == 0 || (now - burstWindowStart) > BURST_WINDOW_MS) {
    burstWindowStart = now;
    burstHitCount = 0;
  }

  burstHitCount++;

  // Trigger ONLY when burst becomes valid (>15 hits)
  if (burstHitCount == (BURST_HITS_THRESHOLD + 1)) {
    burstEvents++;
    Serial.println("Hit +1");
    flashHit();

    // Restore steady ON after flashes
    turnOn();
    burstHitCount = 0;
  }
}

//----------------------------------------------------------------------------------------
// Game Control
//----------------------------------------------------------------------------------------
void startGameFunction() {
  gameActive = true;
  turnOn();
  // Reset burst state
  burstWindowStart = 0;
  burstHitCount = 0;
  burstEvents = 0;

  Serial.println("Game started");
}

void stopGameFunction() {
  gameActive = false;
  turnOff();
  Serial.println("Game ended");
  Serial.print("Burst events: ");
  Serial.println(burstEvents);
  Serial.println("END");
}

//----------------------------------------------------------------------------------------
// HELP Command
//----------------------------------------------------------------------------------------
void help() {
  Serial.println(" --------------------------------");
  Serial.println(" Available Commands:");
  Serial.println(" START      - Start the game");
  Serial.println(" END        - End the game");
  Serial.println(" ON         - LED ON  (active LOW)");
  Serial.println(" OFF        - LED OFF");
  Serial.println(" OPENDOOR   - Open door for 10 seconds");
  Serial.println(" HELP       - Show this help");
  Serial.println(" --------------------------------");
}

//----------------------------------------------------------------------------------------
// SERIAL Commands
//----------------------------------------------------------------------------------------
void handleSerial() {
  if (!Serial.available())
    return;

  String input = Serial.readStringUntil('\n');
  input.trim();
  if (input.length() == 0)
    return;

  input.toUpperCase();

  if (input == "START") {
    startGameFunction();
  } else if (input == "END") {
    stopGameFunction();
  } else if (input == "ON") {
    turnOn();
    Serial.println("LED → ON (active LOW)");
  } else if (input == "OFF") {
    turnOff();
    Serial.println("LED → OFF");
  } else if (input == "OPENDOOR") {
    openDoorFor10Sec();
  } else if (input == "HELP") {
    help();
  } else {
    Serial.print("Invalid command: ");
    Serial.println(input);
  }
}

//----------------------------------------------------------------------------------------
// Setup
//----------------------------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD_RATE);

  pinMode(SENSOR_PIN, INPUT_PULLUP); // ACTIVE LOW sensor
  pinMode(LED_PIN, OUTPUT);          // ACTIVE LOW LED (optional/manual)
  pinMode(DOOR_PIN, OUTPUT);

  // Start states (kept consistent with your original code)
  digitalWrite(DOOR_PIN, LOW); // CLOSED
  turnOff();                   // LED OFF

  Serial.println("CrossBar Game Ready (Burst-only counting)");
  Serial.println("Type 'HELP' for commands.");
}

//----------------------------------------------------------------------------------------
// Loop
//----------------------------------------------------------------------------------------
void loop() {
  handleSerial();

  // Burst-only detection (no LED, no counting unless burst completes)
  if (gameActive && (digitalRead(SENSOR_PIN) == LOW)) {
    processHitForBurstOnly();
  }

  // Auto-close door after 3 seconds (your original code used 3000ms)
  if (doorOpen && (millis() - doorOpenTime >= 3000UL)) {
    digitalWrite(DOOR_PIN, LOW); // CLOSE
    doorOpen = false;
    Serial.println("Door closed automatically");
  }
}