#include <Arduino.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int DHT_PIN = 4;
const int relay = 13;
#define DHT_TYPE DHT11

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

DHT dht(DHT_PIN, DHT_TYPE);

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1);

void setup()
{
  Serial.begin(115200);
  dht.begin();
  pinMode(relay, OUTPUT);

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("Khong tim thay OLED!");
    while (true)
      ;
  }

  display.clearDisplay();
  display.display();
}

void loop()
{
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (isnan(temp) || isnan(hum))
  {
    Serial.println("Khong doc duoc DHT!");

    display.setTextSize(2);
    display.setCursor(0, 20);
    display.println("DHT ERR");
  }
  else
  {
    Serial.println("--------------------");
    Serial.printf("Nhiet do : %.1f C\n", temp);
    Serial.printf("Do am    : %.1f %%\n", hum);

    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("ESP32 Weather");

    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    display.setTextSize(2);

    display.setCursor(0, 18);
    display.print("T:");
    display.print(temp, 1);
    display.print("C");

    display.setCursor(0, 42);
    display.print("H:");
    display.print(hum, 0);
    display.print("%");
  }

  if (temp > 31)
  {
    digitalWrite(relay, HIGH);
  }
  else
  {
    digitalWrite(relay, LOW);
  }

  display.display();

  delay(2000);
}