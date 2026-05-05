#include "RF24.h"
#include <SPI.h> //Include needed Librarys
#include "esp_bt.h"
#include "esp_wifi.h"
#include "esp_random.h"

SPIClass *sp = nullptr; 
SPIClass *hp = nullptr;

RF24 radio(16, 15, 16000000);   // HSPI
RF24 radio1(22, 21, 16000000);  // VSPI


int ch = 45; // start CH in the middle at ch = 45
int ch1 = 45;   

void Sweep() {
  ch  = (ch  + 2) % 80;   // 0, 2, 4, ..., 78, 0, 2, ...
  ch1 = (ch1 + 4) % 80;   // 45, 49, 53, 

  radio.setChannel(ch);
  radio1.setChannel(ch1);
}

void Random() {
  radio.setChannel(random(80));  // Select a random frequency on bluetooth spectrum
  radio1.setChannel(random(80));
  delayMicroseconds(40 + random(60)); // delay and stay on that frequency
}

void initSP() {
  sp = new SPIClass(VSPI);  // Set up the SPI bus
  sp->begin();              // Turn on the bus
  
  if (radio1.begin(sp)) {   // Check if the radio is working
    Serial.println("SP Started!");

    radio1.setAutoAck(false);      // Disable "message received" replies
    radio1.stopListening();        // Set to transmit
    radio1.setRetries(0, 0);       // Don't waste time retrying failed sends
    
    radio1.setPALevel(RF24_PA_MAX, true); // Turn power to 100%
    radio1.setDataRate(RF24_2MBPS);       // Set data speed to max
    radio1.setCRCLength(RF24_CRC_DISABLED); // Turn off error checking

    
    radio1.startConstCarrier(RF24_PA_MAX, ch1); // Start a solid wall of noise on the chosen channel
  } else {
    Serial.println("SP couldn't start!"); // Error if wiring is bad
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

  // CHANGED: proper shutdown order
  esp_wifi_disconnect();
  esp_wifi_stop();
  esp_wifi_deinit();
  esp_bt_controller_disable();
  esp_bt_controller_deinit();

  // CHANGED: seed RNG from hardware
  randomSeed(esp_random());

  initHP();
  delay(10);  // CHANGED: small gap between radio inits
  initSP();
}

void loop() {
  Sweep(); // Calling the functions
  Random();
}