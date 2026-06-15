#include <RadioLib.h>

// Exact SPI Pin configuration for Heltec LoRa V4
#define LORA_NSS  8
#define LORA_DIO1 14
#define LORA_RST  12
#define LORA_BUSY 13

// Front-End Module (FEM) antenna switch pins for Heltec V4
#define FEM_EN  2   // High turns on the amplifier chip power
#define FEM_PA  46  // Low routes the antenna to the RECEIVER chain

// Physical GPIO pin to trigger your gate relay
#define RELAY_PIN 4 

// Paste your discovered fixed-code fob bytes here in HEX format
const uint8_t TARGET_PAYLOAD[] = {0xAA, 0xBB, 0xCC, 0xDD}; 
const size_t PAYLOAD_SIZE = sizeof(TARGET_PAYLOAD);

// Initialize RadioLib with the physical pins
SX1262 radio = new Module(LORA_NSS, LORA_DIO1, LORA_RST, LORA_BUSY);

void setup() {
  Serial.begin(115200);
  while (!Serial); 

  // 1. WAKE UP THE HELTEC V4 ANTENNA HARDWARE
  pinMode(FEM_EN, OUTPUT);
  pinMode(FEM_PA, OUTPUT);
  digitalWrite(FEM_EN, HIGH); // Power up the RF front-end module
  digitalWrite(FEM_PA, LOW);  // Lock the antenna switch into RECEIVE mode

  // 2. Configure physical output relay pin
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Keep gate switch open by default

  Serial.print(F("[Heltec V4] Waking up 868MHz radio... "));
  int state = radio.beginFSK(868.0); // Initialize in FSK mode at 868.0 MHz

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("Radio Online!"));
  } else {
    Serial.print(F("Radio Failed, error code: "));
    Serial.println(state);
    while (true); 
  }

  // 3. Match your key fob's specific radio profile
  radio.setBitRate(4.8);             // 4.8 kbps packet speed
  radio.setFrequencyDeviation(50.0);  // 50 kHz deviation
  radio.setRxBandwidth(156.2);       // 156.2 kHz receiver bandwidth
}

void loop() {
  uint8_t rxBuffer[64]; // Temporary buffer array for the data bytes
  
  // Instruct the radio to look for incoming packets
  int state = radio.receive(rxBuffer, 64);

  if (state == RADIOLIB_ERR_NONE) {
    size_t length = radio.getPacketLength();
    Serial.print(F("[Fob Detected] Bytes received: "));
    Serial.println(length);

    // Print the code out to the Serial Monitor so you can read it
    Serial.print(F("Payload HEX: "));
    for (size_t i = 0; i < length; i++) {
      if (rxBuffer[i] < 0x10) Serial.print("0");
      Serial.print(rxBuffer[i], HEX);
      Serial.print(" ");
    }
    Serial.println();

    // Verify if the payload matches your authorized key
    if (length >= PAYLOAD_SIZE) {
      bool matchesAuthorizedKey = true;
      for (size_t i = 0; i < PAYLOAD_SIZE; i++) {
        if (rxBuffer[i] != TARGET_PAYLOAD[i]) {
          matchesAuthorizedKey = false;
          break;
        }
      }

      // Execute gate trigger if authenticated
      if (matchesAuthorizedKey) {
        Serial.println(F("[ACCESS GRANTED] Opening gate relay..."));
        digitalWrite(RELAY_PIN, HIGH); // Complete the gate circuit
        delay(800);                    // Hold "button press" down for 800ms
        digitalWrite(RELAY_PIN, LOW);  // Release gate circuit
        Serial.println(F("[SYSTEM] Circuit open. Listening again..."));
      } else {
        Serial.println(F("[ACCESS DENIED] Signal did not match authorized key."));
      }
    }
  }
}
