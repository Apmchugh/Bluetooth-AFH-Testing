#include "RF24.h"
#include <SPI.h>
#include "esp_bt.h"
#include "esp_wifi.h"
#include "esp_random.h"

SPIClass *sp = nullptr;
SPIClass *hp = nullptr;

RF24 radio(16, 15, 16000000);
RF24 radio1(22, 21, 16000000);


enum JamMode {
  MODE_OFF,           // Carriers parked at out-of-band channel
  MODE_BROADBAND,     // Original dual-mode: full 2.4 GHz coverage
  MODE_BLE_TARGETED   // Only BLE channel centers
};

volatile JamMode currentMode = MODE_BROADBAND;

// ============================================================
// Channel lists
// ============================================================
const byte ble_channels[] = {
   2,  4,  6,  8, 10, 12, 14, 16, 18, 20,
  22, 24, 26, 28, 30, 32, 34, 36, 38, 40,
  42, 44, 46, 48, 50, 52, 54, 56, 58, 60,
  62, 64, 66, 68, 70, 72, 74, 76, 78, 80
};
const size_t BLE_COUNT = sizeof(ble_channels) / sizeof(ble_channels[0]);

// Sweep state for both modes
int ch  = 45;
int ch1 = 45;


int bleSweepIdxA = 0;
int bleSweepIdxB = 20;


const int PIN_BTN_BROADBAND = 25;
const int PIN_BTN_BLE       = 26;
const int PIN_BTN_OFF       = 27;

// 'volatile' tells the compiler these values can change at any time
volatile bool btnBroadbandPressed = false; // 
volatile bool btnBlePressed       = false; // 
volatile bool btnOffPressed       = false; // 

// Stores the timestamp of the last valid button press to prevent "bounce"
volatile uint32_t lastButtonTime = 0;
// Minimum time (200ms) between clicks to count as a new press
const uint32_t DEBOUNCE_MS = 200;

// IRAM_ATTR puts this function in the ESP32's fast RAM for immediate execution
void IRAM_ATTR onButtonBroadband() {
  uint32_t now = millis(); // Get current time in milliseconds
  
  // Check if enough time has passed since the last press (the debounce check)
  if (now - lastButtonTime > DEBOUNCE_MS) {
    btnBroadbandPressed = true; // Signal the main loop that this button was hit
    lastButtonTime = now;       // Update the timestamp for the next check
  }
}

void IRAM_ATTR onButtonBle() {
  uint32_t now = millis();
  if (now - lastButtonTime > DEBOUNCE_MS) {
    btnBlePressed = true;
    lastButtonTime = now;
  }
}

void IRAM_ATTR onButtonOff() {
  uint32_t now = millis();
  if (now - lastButtonTime > DEBOUNCE_MS) {
    btnOffPressed = true;
    lastButtonTime = now;
  }
}




// Broadband structured sweep 
void broadbandSweep() {
  
  ch  = (ch  + 2) % 80;   // 0, 2, 4, ..., 78, 0, 2, ...
  ch1 = (ch1 + 4) % 80;   // 45, 49, 53, ..., wraps cleanly

  radio.setChannel(ch);
  radio1.setChannel(ch1);
}

// Broadband random hop 
void broadbandRandom() {
  radio.setChannel(random(80));
  radio1.setChannel(random(80));
  delayMicroseconds(40 + random(60));
}

// BLE-targeted structured sweep
void bleSweep() {
  radio.setChannel(ble_channels[bleSweepIdxA]);
  radio1.setChannel(ble_channels[bleSweepIdxB]);
  bleSweepIdxA = (bleSweepIdxA + 1) % BLE_COUNT;
  bleSweepIdxB = (bleSweepIdxB + 3) % BLE_COUNT;
}

// BLE-targeted random hop
void bleRandom() {
  radio.setChannel(ble_channels[random(BLE_COUNT)]);
  radio1.setChannel(ble_channels[random(BLE_COUNT)]);
  delayMicroseconds(40 + random(60));
}

// Park the carriers at out-of-band channel for OFF mode
void parkCarriers() {
  radio.setChannel(125);
  radio1.setChannel(125);
}


void initSP() {
  sp = new SPIClass(VSPI);
  sp->begin();
  if (radio1.begin(sp)) {
    Serial.println("SP Started!");
    radio1.setAutoAck(false);
    radio1.stopListening();
    radio1.setRetries(0, 0);
    radio1.setPALevel(RF24_PA_MAX, true);
    radio1.setDataRate(RF24_2MBPS);
    radio1.setCRCLength(RF24_CRC_DISABLED);
    radio1.startConstCarrier(RF24_PA_MAX, ch1);
  } else {
    Serial.println("SP couldn't start!");
  }
}

void initHP() {
  hp = new SPIClass(HSPI);
  hp->begin();
  if (radio.begin(hp)) {
    Serial.println("HP Started!");
    radio.setAutoAck(false);
    radio.stopListening();
    radio.setRetries(0, 0);
    radio.setPALevel(RF24_PA_MAX, true);
    radio.setDataRate(RF24_2MBPS);
    radio.setCRCLength(RF24_CRC_DISABLED);
    radio.startConstCarrier(RF24_PA_MAX, ch);
  } else {
    Serial.println("HP couldn't start!");
  }
}


void setup() {
  Serial.begin(115200);
  delay(100);

  esp_wifi_disconnect();
  esp_wifi_stop();
  esp_wifi_deinit();
  esp_bt_controller_disable();
  esp_bt_controller_deinit();

  randomSeed(esp_random());

  Serial.println("\n=== nRF24 Jammer (multi-mode) ===");
  Serial.println("Buttons: GPIO25=Broadband, GPIO26=BLE, GPIO27=Off");
  Serial.println();

  // Configure buttons with internal pull-ups
  pinMode(PIN_BTN_BROADBAND, INPUT_PULLUP);
  pinMode(PIN_BTN_BLE,       INPUT_PULLUP);
  pinMode(PIN_BTN_OFF,       INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(PIN_BTN_BROADBAND), onButtonBroadband, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_BLE),       onButtonBle,       FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_OFF),       onButtonOff,       FALLING);

  initHP();
  delay(10);
  initSP();

  Serial.println("Starting in BROADBAND mode.");
}



void handleButtons() {
  if (btnBroadbandPressed) {
    btnBroadbandPressed = false;
    currentMode = MODE_BROADBAND;
    Serial.printf("[%lu] MODE: BROADBAND\n", millis());
  }
  if (btnBlePressed) {
    btnBlePressed = false;
    currentMode = MODE_BLE_TARGETED;
    Serial.printf("[%lu] MODE: BLE_TARGETED\n", millis());
  }
  if (btnOffPressed) {
    btnOffPressed = false;
    currentMode = MODE_OFF;
    Serial.printf("[%lu] MODE: OFF\n", millis());
  }
}


void loop() {
  handleButtons();

  switch (currentMode) {
    case MODE_BROADBAND:
      broadbandSweep();
      broadbandRandom();
      break;

    case MODE_BLE_TARGETED:
      bleSweep();
      bleRandom();
      break;

    case MODE_OFF:
      parkCarriers();
      delay(10);  // no need to spin in OFF mode
      break;
  }
}