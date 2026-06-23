#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

// Precise internal hardware pin bindings for the Heltec V4
const int LORA_NSS  = 8;
const int LORA_DIO1 = 14;
const int LORA_RST  = 12;
const int LORA_BUSY = 13;

// True Heltec V4 physical power rails and amplifier switches
#define FEM_EN     2    // Main Frontend enable pin
#define VFEM_PWR   7    // V4 Specific RF Voltage power line 
#define FEM_PA     46   // Transmit Power Amplifier antenna path switch

SX1262 radio = new Module(LORA_NSS, LORA_DIO1, LORA_RST, LORA_BUSY);

// Target frequency parameters (expressed in MHz floats)
const float FREQ_ON  = 868.30f; // Active target frequency of your key fob
const float FREQ_OFF = 867.00f; // Dead frequency to fake a zero-power drop

// Precise microsecond clock window required for register updates over SPI
const int BIT_PERIOD = 1200; 

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println(F("\n--- Heltec V4 Frequency-Shift Key Fob Programmer ---"));
  
  // Power up the Heltec V4 Front-End circuits
  pinMode(FEM_EN, OUTPUT);
  digitalWrite(FEM_EN, HIGH); 
  pinMode(VFEM_PWR, OUTPUT);
  digitalWrite(VFEM_PWR, HIGH); 
  
  // Open the transmission path gateway to the physical SMA antenna port
  pinMode(FEM_PA, OUTPUT);
  digitalWrite(FEM_PA, HIGH); 
  delay(100);

  Serial.print(F("[SX1262] Initializing Radio Layer... "));
  
  // The Heltec V4 relies on a native 3.3V reference clock driven by DIO3.
  // Passing 3.3 as the 4th parameter prevents the -707 SPI error from triggering.
  int state = radio.beginFSK(FREQ_ON, 2.0f, 5.0f, 3.3f, false);
  
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("Base Init OK."));
  } else {
    Serial.printf("Failed, code %d\n", state);
    while (true);
  }

  // Set physical output transmission power to absolute maximum (22 dBm)
  radio.setOutputPower(22);

  // Engage the transmitter into continuous wave output mode permanently
  radio.transmitDirect(); 
}

// Low-level function using the public API with skipCalibration set to true
void sendFakeOOKBitstream(const char* bitstream) {
  int i = 0;
  while (bitstream[i] != '\0') {
    if (bitstream[i] == '1') {
      // Public function: setFrequency(MHz, skipCalibration = true)
      // Hop straight to 868.3 MHz to turn signal "ON"
      radio.setFrequency(FREQ_ON, true);
      delayMicroseconds(BIT_PERIOD);
    } else {
      // Hop down to 867.0 MHz to turn signal "OFF"
      radio.setFrequency(FREQ_OFF, true);
      delayMicroseconds(BIT_PERIOD);
    }
    i++;
  }
  // Return to silent frequency between bursts
  radio.setFrequency(FREQ_OFF, true);
}

void loop() {
  Serial.println(F("[SX1262] Sending Frequency-Shifted Pulse Loop... Hold fob close!"));

  // Fixed-code 40-bit key fob pulse pattern
  // Modify this string of 1s and 0s to alter the code sent to the buttons
  const char* cloneCode = "0000000010101010101111000011110011110000";

  // Blast the sequence 20 times back-to-back to generate a steady 
  // transmission window for the learning key fob.
  for(int r = 0; r < 20; r++) {
    sendFakeOOKBitstream(cloneCode);
    delay(15); // Gap between code frames
  }

  Serial.println(F("Burst Cycle Finished. Pausing 5 seconds..."));
  delay(5000); 
}
