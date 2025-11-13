// ===== ESP32 AC Dimmer using 3 Push Buttons =====
// Components: BT136 + MOC3021 + PC817
// Works with ESP32 core 3.x (Arduino IDE 2.x)
// ================================================

#define ZC_PIN   27    // Zero-cross detect (from PC817)
#define PWM_PIN  25    // Output to MOC3021
#define BTN_ONOFF 5    // ON/OFF button
#define BTN_UP   18    // Brightness increase
#define BTN_DOWN 19    // Brightness decrease

volatile bool powerState = false;  // false = off, true = on
volatile int brightness = 0;       // 0–100 %
int delayTime = 0;

hw_timer_t *triacTimer = NULL;
unsigned long lastBtnTime = 0;     // debounce

// --- TRIAC trigger pulse ---
void IRAM_ATTR fireTriac() {
  digitalWrite(PWM_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(PWM_PIN, LOW);
}

// --- Zero-cross interrupt ---
void IRAM_ATTR zeroCrossISR() {
  if (!powerState || brightness <= 0) return; // Off

  if (delayTime <= 0) {
    fireTriac(); // Full ON
  } else {
    timerWrite(triacTimer, 0);
    timerAlarm(triacTimer, delayTime, false, 0);
  }
}

// --- Debounce helper ---
bool buttonPressed(int pin) {
  if (digitalRead(pin) == HIGH) {
    if (millis() - lastBtnTime > 200) { // 200 ms debounce
      lastBtnTime = millis();
      return true;
    }
  }
  return false;
}

void setup() {
  pinMode(ZC_PIN, INPUT);
  pinMode(PWM_PIN, OUTPUT);
  digitalWrite(PWM_PIN, LOW);

  pinMode(BTN_ONOFF, INPUT);
  pinMode(BTN_UP, INPUT);
  pinMode(BTN_DOWN, INPUT);

  attachInterrupt(digitalPinToInterrupt(ZC_PIN), zeroCrossISR, RISING);

  triacTimer = timerBegin(1000000);   // 1 MHz = 1 µs tick
  timerAttachInterrupt(triacTimer, &fireTriac);

  Serial.begin(115200);
  Serial.println("ESP32 Dimmer Ready");
}

void loop() {
  // --- Handle ON/OFF toggle ---
  if (buttonPressed(BTN_ONOFF)) {
    powerState = !powerState;
    Serial.print("Power: ");
    Serial.println(powerState ? "ON" : "OFF");
  }

  // --- Handle brightness UP ---
  if (buttonPressed(BTN_UP) && powerState) {
    brightness += 1;
    if (brightness > 100) brightness = 100;
  }

  // --- Handle brightness DOWN ---
  if (buttonPressed(BTN_DOWN) && powerState) {
    brightness -= 1;
    if (brightness < 0) brightness = 0;
  }

  // --- Calculate delay based on brightness ---
  if (!powerState || brightness == 0) {
    delayTime = 10000; // Off
  } else if (brightness >= 100) {
    delayTime = 0; // Full on
  } else {
    delayTime = map(brightness, 0, 100, 8200, 500);
  }

  // --- Debug monitor ---
  Serial.print("Brightness: ");
  Serial.print(brightness);
  Serial.print("%   Delay: ");
  Serial.print(delayTime);
  Serial.println(" us");

  delay(1);
}
