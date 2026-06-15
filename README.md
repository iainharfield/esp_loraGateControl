# esp_loraGateControl
LoRa gate controller


2. How to Discover Your Fob's Payload
Because you are running custom code, you probably don't know the exact hex bytes your key fob is blasting out yet.
1.	Upload the code above exactly as it is written.
2.	Open the Arduino Serial Monitor set to 115200 baud.
3.	Stand near the Heltec V4 and click your gate key fob.
4.	Watch the serial monitor. When it prints [Radio] Raw HEX: AA BB CC DD..., write down those hex values!
5.	Update the TARGET_PAYLOAD[] array at the top of the code with your discovered numbers and re-upload the sketch to secure your lock mechanism.

3. Quick Wiring Diagram (Heltec to Relay)
Ensure you isolate the gate panel's electricity from your micro-controller. [1]
text
 [ Heltec LoRa V4 ]                    [ Low-Level Trigger Relay Module ]
      3V3 Pin  ---------------------------->  VCC Pin
      GND Pin  ---------------------------->  GND Pin
      GPIO 4   ---------------------------->  IN / Signal Pin
                                                  |
                                      [Relay Output Screw Terminals]
                                       NO (Normally Open) ---> Wall button terminal A
                                       COM (Common)       ---> Wall button terminal B

If you start testing, let me know:
•	Do you see data packets appearing in the Serial Monitor when you press the button?
•	What relay module (5V or 3.3V optocoupler) are you planning to use to interface with your gate?
