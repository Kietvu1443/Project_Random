#include <Arduino.h>
#define FAN_PIN 18
#define POT_PIN 34

const int channel = 0;
const int freq = 25000;
const int resolution = 8;

void setup() {
  Serial.begin(115200);

  ledcSetup(channel, freq, resolution);
  ledcAttachPin(FAN_PIN, channel);
}

void loop() {
  int pot = analogRead(POT_PIN);        // 0 - 4095
  int duty = map(pot, 0, 4095, 0, 255); // 0 - 255

  ledcWrite(channel, duty);

  Serial.print("ADC: ");
  Serial.print(pot);
  Serial.print(" | PWM: ");
  Serial.println(duty);

  delay(100);
}