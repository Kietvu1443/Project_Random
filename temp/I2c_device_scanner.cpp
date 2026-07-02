#include <Arduino.h>
#include <Wire.h>

void setup() {
    Serial.begin(115200);
    Wire.begin(21, 22);   // SDA = 21, SCL = 22
}

void loop() {
    Serial.println("\n===== I2C Scan =====");

    byte count = 0;

    for (byte address = 1; address < 127; address++) {
        Wire.beginTransmission(address);

        if (Wire.endTransmission() == 0) {
            Serial.print("Found device at 0x");
            if (address < 16) Serial.print("0");
            Serial.println(address, HEX);
            count++;
        }

        delay(2);
    }

    if (count == 0) {
        Serial.println("No I2C devices found!");
    } else {
        Serial.print("Total devices: ");
        Serial.println(count);
    }

    delay(1000);   // Quét lại mỗi 1 giây
}