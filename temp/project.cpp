#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define DHTPIN 15
#define DHTTYPE DHT11

#define LDR_PIN 27
#define POT_PIN 34

#define TRIG_PIN 32
#define ECHO_PIN 33

#define PIR_PIN 35
#define BUTTON_PIN 4

#define LED_PIN 19
#define LAMP_PIN 14
#define BUZZER_PIN 5
#define RELAY_PIN 18
#define SERVO_PIN 13

DHT dht(DHTPIN, DHTTYPE);

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1);

Servo myServo;

bool autoMode = true;

bool lastButtonState = HIGH;

float temperature;
float humidity;


int potValue;

float thresholdTemp;

long distanceCM;

bool motionDetected;
bool night = false;

String systemState = "NORMAL";
String fanState = "LOW";

unsigned long previousLoopTime = 0;
const unsigned long loopInterval = 500;

unsigned long lastButtonTime = 0;
const unsigned long debounceDelay = 500;

long readDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration =
      pulseIn(ECHO_PIN, HIGH, 30000);

  long distance =
      duration * 0.034 / 2;

  return distance;
}

void setNormal()
{
  systemState = "NORMAL";

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LAMP_PIN, LOW);
  digitalWrite(RELAY_PIN, LOW);

}

void setNight()
{
  systemState = "NIGHT";

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LAMP_PIN, HIGH);
}

void setWarningOrange()
{
  systemState = "WARNING";

  digitalWrite(LED_PIN, HIGH);

  if (night)
  {
      digitalWrite(LAMP_PIN, HIGH);
  }

  tone(BUZZER_PIN, 1000);
}

void setWarningRed()
{
  systemState = "HIGH TEMP";

  digitalWrite(LED_PIN, HIGH);

  tone(BUZZER_PIN, 1000);
}

void updateDisplays()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print((int)temperature);

  lcd.print(" H:");
  lcd.print((int)humidity);

  lcd.setCursor(0, 1);

  if (temperature > thresholdTemp)
  {
    lcd.print("TEMP WARNING");
  }
  else if (motionDetected)
  {
    lcd.print("INTRUDER");
  }
  else if (distanceCM < 20)
  {
    lcd.print("VISITOR");
  }
  else if (night)
  {
    lcd.print("NIGHT MODE");
  }
  else
  {
    lcd.print("TH:");
    lcd.print((int)thresholdTemp);

    lcd.print(" F:");
    lcd.print(fanState);
  }

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(WHITE);

  display.setCursor(0, 0);
  display.print("Temp:");
  display.println(temperature);

  display.print("Hum :");
  display.println(humidity);

  display.print("Light:");
  display.println(
      night ? "NIGHT" : "DAY");

  display.print("Dist:");
  display.println(distanceCM);

  display.print("Motion:");
  display.println(
      motionDetected ? "YES" : "NO");

  display.print("Mode:");
  display.println(
      autoMode ? "AUTO" : "MANUAL");


  display.print("State:");
  display.println(systemState);

  display.display();
}

void printSerial()
{
  Serial.println("========== SMART ROOM ==========");

  Serial.print("Temperature : ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity    : ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("Threshold   : ");
  Serial.print(thresholdTemp);
  Serial.println(" C");

  Serial.print("Light       : ");
  Serial.println(night ? "NIGHT": "DAY");

  Serial.print("Distance    : ");
  Serial.print(distanceCM);
  Serial.println(" cm");

  Serial.print("Motion      : ");
  Serial.println(motionDetected ? "DETECTED" : "NONE");

  Serial.print("Mode        : ");
  Serial.println(autoMode ? "AUTO" : "MANUAL");

  Serial.print("Fan State   : ");
  Serial.println(fanState);

  Serial.print("Relay       : ");
  Serial.println(digitalRead(RELAY_PIN) ? "ON" : "OFF");

  Serial.print("Lamp        : ");
  Serial.println(digitalRead(LAMP_PIN) ? "ON" : "OFF");

  Serial.print("Servo Angle : ");
  Serial.println(myServo.read());

  Serial.print("ADC Value  : ");
  Serial.println(potValue);

  Serial.print("Voltage    : ");
  Serial.println(
      potValue * 3.3 / 4095.0,
      2);

  if (temperature > thresholdTemp)
  {
    Serial.println("STATUS      : HIGH TEMP");
  }
  else if (motionDetected)
  {
    Serial.println("STATUS      : INTRUDER ALERT");
  }
  else if (distanceCM < 20)
  {
    Serial.println("STATUS      : VISITOR DETECT");
  }
  else if (night)
  {
    Serial.println("STATUS      : NIGHT MODE");
  }
  else
  {
    Serial.println("STATUS      : NORMAL");
  }

  Serial.print("PWM Value  : ");
  Serial.println(potValue);

  Serial.println("================================");
  Serial.println();
}

void setup()
{
  Serial.begin(115200);

  dht.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(PIR_PIN, INPUT);

  pinMode(BUTTON_PIN,
          INPUT_PULLUP);

  pinMode(LED_PIN, OUTPUT);
  pinMode(LAMP_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  myServo.attach(SERVO_PIN);

  lcd.init();
  lcd.backlight();

  display.begin(
      SSD1306_SWITCHCAPVCC,
      0x3C);

  setNormal();
}

void loop()
{
  unsigned long currentMillis = millis();

  if (currentMillis - previousLoopTime < loopInterval)
  {
    return;
  }

  previousLoopTime = currentMillis;

  bool buttonState =
      digitalRead(BUTTON_PIN);

  if (buttonState == LOW &&
      lastButtonState == HIGH &&
      currentMillis - lastButtonTime >= debounceDelay)
  {
    autoMode = !autoMode;
    lastButtonTime = currentMillis;
  }

  lastButtonState = buttonState;

  temperature =
      dht.readTemperature();

  humidity =
      dht.readHumidity();

  potValue =
      analogRead(POT_PIN);

  thresholdTemp =
      map(
          potValue,
          0,
          4095,
          20,
          50);

  distanceCM =
      readDistance();

  motionDetected =
      digitalRead(PIR_PIN) == LOW;
  night = 
        digitalRead(LDR_PIN) == HIGH;
  

  noTone(BUZZER_PIN);

  if (autoMode)
  {
    if (temperature > thresholdTemp)
    {
      digitalWrite(RELAY_PIN, HIGH);
      myServo.write(180);

      fanState = "HIGH";

      setWarningRed();
    }
    else
    {
      digitalWrite(RELAY_PIN, LOW);
      myServo.write(0);

      fanState = "LOW";


      bool visitor =
          distanceCM < 20;

      if (night &&
          (motionDetected || visitor))
      {
        setWarningOrange();
      }
      else if (visitor)
      {
        setWarningOrange();
      }
      else if (motionDetected)
      {
        setWarningOrange();
      }
      else if (night)
      {
        setNight();
      }
      else
      {
        setNormal();
      }
    }
  }

  else
  {
    digitalWrite(LAMP_PIN, LOW);
    int angle =
        map(
            potValue,
            0,
            4095,
            0,
            180);

    myServo.write(angle);

    if (angle > 20)
    {
      digitalWrite(RELAY_PIN, HIGH);
      fanState = "HIGH";
    }
    else
    {
      digitalWrite(RELAY_PIN, LOW);
      fanState = "LOW";
    }

    setNormal();
  }

  updateDisplays();
  printSerial();
}