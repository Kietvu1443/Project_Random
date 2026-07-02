#include <Arduino.h>
#include <ESP32Servo.h>

#define SERVO_PIN 13   // Đổi nếu bạn cắm chân khác

Servo myServo;

void setup() {
  Serial.begin(115200);

  myServo.attach(SERVO_PIN);

  Serial.println("Servo Test Start");

  myServo.write(0);
  Serial.println("0 degrees");
  delay(2000);

  myServo.write(90);
  Serial.println("90 degrees");
  delay(2000);

  myServo.write(180);
  Serial.println("180 degrees");
  delay(2000);
}

void loop() {
  myServo.write(0);
  Serial.println("0 degrees");
  delay(2000);

  myServo.write(90);
  Serial.println("90 degrees");
  delay(2000);

  myServo.write(180);
  Serial.println("180 degrees");
  delay(2000);
}