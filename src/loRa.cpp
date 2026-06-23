#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

// Internal hardware pin maps explicitly for Heltec V4
#define LORA_SCK   9    
#define LORA_MISO  11   
#define LORA_MOSI  10   
#define LORA_NSS   8    
#define LORA_RST   12   
#define LORA_BUSY  13   
#define LORA_DIO1  14   

// True Heltec V4 physical power rails and receiver switches
#define FEM_EN     2    // Main Frontend enable pin
#define VFEM_PWR   7    // V4 Specific RF Voltage power line 
#define FEM_PA     46   // Keep LOW to clear the path for the LNA receiving matrix

// OUTPUT TRIGGER PINS
#define TARGET_OUTPUT_PIN  4   // External pin to toggle (Connect your device here)
#define ONBOARD_LED_PIN    35  // Onboard white LED on the Heltec V4

SPIClass loraSPI(FSPI); 
SX1262 radio = new Module(LORA_NSS, LORA_DIO1, LORA_RST, LORA_BUSY, loraSPI);

// RSSI threshold matching the power spikes observed during your test
const float RSSI_THRESHOLD = -75.0; 

// Timing tolerance windows based on your capture log (in microseconds)
const int MIN_SHORT_HIGH = 450;
const int MAX_SHORT_HIGH = 850;
const int MIN_LONG_HIGH  = 1000;
const int MAX_LONG_HIGH  = 1600;
const int MIN_SYNC_LOW   = 7000;

unsigned long lastTransitionTime = 0;
bool lastSignalState = false;

// String buffer to accumulate incoming bits dynamically
String bitBuffer = "";

void setup() {
  Serial.begin(115200);
  while (!Serial); 
  delay(1000);
  Serial.println(F("\n--- Heltec V4 Schartec Pattern Matcher & Trigger ---"));
  Serial.println(F("Monitoring continuously for exact button code '000000001111'..."));
  
  // Initialize the output pins
  pinMode(TARGET_OUTPUT_PIN, OUTPUT);
  pinMode(ONBOARD_LED_PIN, OUTPUT);
  digitalWrite(TARGET_OUTPUT_PIN, LOW);
  digitalWrite(ONBOARD_LED_PIN, LOW);

  // Power up the physical reception components on the Heltec V4 circuit board
  pinMode(FEM_EN, OUTPUT);
  digitalWrite(FEM_EN, HIGH); 
  pinMode(VFEM_PWR, OUTPUT);
  digitalWrite(VFEM_PWR, HIGH); 
  pinMode(FEM_PA, OUTPUT);
  digitalWrite(FEM_PA, LOW); 
  delay(100);

  // Bind the internal physical SPI bus routing
  loraSPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);

  // Initialize the FSK/OOK baseline with a 3.3V clock power step
  int state = radio.beginFSK(868.3, 2.0, 5.0, 3.3, false);
  
  if (state == RADIOLIB_ERR_NONE) {
    radio.setFrequency(868.3);
    radio.setRxBandwidth(156.2); // Keep filter window wide open
    radio.startReceive();
    lastTransitionTime = micros();
  } else {
    Serial.printf("Base FSK Mode failure, code %d\n", state);
    while (true);
  }
}

// Evaluation routine executed on every detected frame sync gap
void checkDecodedPattern() {
  if (bitBuffer.length() > 0) {
    // Check if the accumulated string exactly matches your captured button pattern
    if (bitBuffer == "000000001111") {
      Serial.println(F("[MATCH DETECTED] Code '000000001111' matched! Toggling GPIO pins."));
      
      // Flip the electrical logic states of the target output pins
      bool nextState = !digitalRead(TARGET_OUTPUT_PIN);
      digitalWrite(TARGET_OUTPUT_PIN, nextState);
      digitalWrite(ONBOARD_LED_PIN, nextState); 
    } else {
      // Print an info message if noise or an unmapped button was read
      Serial.print(F("[INFO] Received different frame string: "));
      Serial.println(bitBuffer);
    }
    
    // Wipe the string registry clean to prepare for the next incoming transmission frame
    bitBuffer = "";
  }
}

void loop() {
  // Sample the live instantaneous register power over SPI
  float currentRssi = radio.getRSSI(false);
  bool currentSignalState = (currentRssi > RSSI_THRESHOLD);

  // If the signal has just flipped states (Wave appeared or vanished)
  if (currentSignalState != lastSignalState) {
    unsigned long currentTime = micros();
    unsigned long pulseWidth = currentTime - lastTransitionTime;

    // Filter out microsecond noise spikes under 150us
    if (pulseWidth > 150) {
      if (lastSignalState == true) {
        // A HIGH pulse just ended. Append the decoded bit state to our string buffer.
        if (pulseWidth >= MIN_SHORT_HIGH && pulseWidth <= MAX_SHORT_HIGH) {
          bitBuffer += "0";
        } 
        else if (pulseWidth >= MIN_LONG_HIGH && pulseWidth <= MAX_LONG_HIGH) {
          bitBuffer += "1";
        }
      } 
      else {
        // A LOW pulse just ended. 
        // If it is the long end-of-frame synchronization gap, process the pattern check.
        if (pulseWidth >= MIN_SYNC_LOW) {
          checkDecodedPattern();
        }
      }
    }
    
    lastTransitionTime = currentTime;
    lastSignalState = currentSignalState;
  }
}


