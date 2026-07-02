#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#define MPU_ADDR 0x68
#define buzzer_pin 5
#define led_pin 4

int16_t ax, ay, az;
int16_t gx, gy, gz;
int16_t tempRaw;

bool fallDetected = false;
unsigned long impactTime = 0;

void writeRegister(uint8_t reg, uint8_t value)
{
	Wire.beginTransmission(MPU_ADDR);
	Wire.write(reg);
	Wire.write(value);
	Wire.endTransmission();
}
void led_blink()
{
	digitalWrite(led_pin, HIGH);
	delay(200);
	digitalWrite(led_pin, LOW);
	delay(200);
}

void alarm() {
    for (int i = 0; i < 15; i++) {
        digitalWrite(buzzer_pin, HIGH);
        digitalWrite(led_pin, HIGH);
        delay(200);

        digitalWrite(buzzer_pin, LOW);
        digitalWrite(led_pin, LOW);
        delay(200);
    }
}

void readRegisters(uint8_t reg, uint8_t count, uint8_t *data)
{
	Wire.beginTransmission(MPU_ADDR);
	Wire.write(reg);
	Wire.endTransmission(false);

	Wire.requestFrom(MPU_ADDR, count);

	uint8_t i = 0;
	while (Wire.available() && i < count)
	{
		data[i++] = Wire.read();
	}
}

void setup()
{
	Serial.begin(115200);
	Wire.begin(21, 22);

	delay(100);
	pinMode(buzzer_pin, OUTPUT);
	pinMode(led_pin, OUTPUT);

	digitalWrite(buzzer_pin, LOW);
	digitalWrite(led_pin, LOW);

	// Đánh thức cảm biến
	writeRegister(0x6B, 0x00);

	// Accelerometer ±2g
	writeRegister(0x1C, 0x00);

	// Gyroscope ±250 dps
	writeRegister(0x1B, 0x00);

	Serial.println("MPU6500 Ready");
}

void loop()
{

	uint8_t data[14];
	readRegisters(0x3B, 14, data);

	ax = (data[0] << 8) | data[1];
	ay = (data[2] << 8) | data[3];
	az = (data[4] << 8) | data[5];

	gx = (data[8] << 8) | data[9];
	gy = (data[10] << 8) | data[11];
	gz = (data[12] << 8) | data[13];

	float ax_g = ax / 16384.0;
	float ay_g = ay / 16384.0;
	float az_g = az / 16384.0;

	float acc = sqrt(ax_g * ax_g + ay_g * ay_g + az_g * az_g);

	float roll = atan2(ay_g, az_g) * 180.0 / PI;
	float pitch = atan2(-ax_g,
						sqrt(ay_g * ay_g + az_g * az_g)) *
				  180.0 / PI;

	Serial.print("ACC=");
	Serial.print(acc, 2);

	Serial.print("  Roll=");
	Serial.print(roll, 1);

	Serial.print("  Pitch=");
	Serial.println(pitch, 1);

	// Phát hiện va chạm
	if (acc > 2.5)
	{
		impactTime = millis();
	}

	// Sau va chạm kiểm tra có nằm không
	if (impactTime != 0 &&
		millis() - impactTime < 1500)
	{

		if (abs(roll) > 60 || abs(pitch) > 60)
		{
			fallDetected = true;
		}
	}

	if (fallDetected)
	{

		Serial.println("=================");
		Serial.println("FALL DETECTED!!!");
		Serial.println("=================");


		alarm();


		fallDetected = false;
		impactTime = 0;
	}

	delay(100);
}