/*************************************************************
 * SMART BIN - FILE 1
 * ESP32 + OLED + ERa + Servo + HC-SR04
 * Step 1: System Initialization
 *************************************************************/

// #define ERA_DEBUG

#define DEFAULT_MQTT_HOST "mqtt1.eoh.io"
#define ERA_AUTH_TOKEN "1ebc0c52-86af-4dde-b841-509e07124524"

#include <Arduino.h>
#include <ERa.hpp>

#include <Wire.h>
#include <ESP32Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/*==========================
  WiFi
==========================*/

const char ssid[] = "Vo Kiet";
const char pass[] = "152647kiet@";

WiFiClient mbTcpClient;

/*==========================
  OLED
==========================*/

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

/*==========================
  Pin
==========================*/

#define TRIG_PIN 32
#define ECHO_PIN 33

#define SERVO_PIN 13

#define IR_TRASH_PIN 26
#define IR_FULL_PIN 27

#define GREEN_LED 18
#define RED_LED 19

/*==========================
  Objects
==========================*/

Servo lidServo;

/*==========================
  Variables
==========================*/

int trashCount = 0;

float distanceCM = 0;

const int OPEN_DISTANCE = 20; // cm

const int CLOSE_ANGLE = 90;
const int OPEN_ANGLE  = 180;

bool trashDetected = false;
bool lastIRState = HIGH;

unsigned long closeTimer = 0;

unsigned long fullTimer = 0;

unsigned long maintenanceTimer = 0;
bool maintenanceFinished = false;

const unsigned long MAINTENANCE_DELAY = 5000; // 5 giây tu khi ir het bị che
const unsigned long CLOSE_DELAY = 2000; // tg dong thung rac khi rac da dc detect
const unsigned long ULTRASONIC_TIMEOUT = 30000;

bool fullChecking = false;

const unsigned long FULL_DELAY = 5000; // 5 coldown den khi thung rac full

/*==========================
  System State
==========================*/

enum SystemState
{
  READY,
  WAITING_TRASH,
  FULL,
  MAINTENANCE
};

SystemState state = READY;
void updateLED();

/*==========================
  OLED
==========================*/

void showStatus(String line1, String line2)
{
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 18);
  display.println(line1);

  display.setCursor(0, 38);
  display.println(line2);

  display.display();
}

void openLid()
{
  lidServo.write(OPEN_ANGLE);

  state = WAITING_TRASH;

  showStatus("WELCOME", "Please Throw");
  updateLED();
  Serial.println("Lid Open");
}

void closeLid()
{
    lidServo.write(CLOSE_ANGLE);

    showStatus("SMART BIN", "System Ready");

    trashDetected = false;

    updateLED();

    Serial.println("Lid Close");
}

void checkVisitor()
{
    if (state == FULL)
    {
        if(distanceCM > 0 && distanceCM <= OPEN_DISTANCE)
        {
            showStatus("WARNING", "BIN FULL");
        }
        return;
    }

    if(state != READY)
        return;

    if(distanceCM > 0 && distanceCM <= OPEN_DISTANCE)
    {
        openLid();
    }
}

void checkTrash()
{
  if (state != WAITING_TRASH)
    return;

  bool currentIRState = digitalRead(IR_TRASH_PIN);

  if (lastIRState == HIGH && currentIRState == LOW)
  {
    trashDetected = true;

    trashCount++;

    showStatus("THANK YOU", "Trash Added");

    Serial.println("Trash Detected");

    closeTimer = millis();
  }

  lastIRState = currentIRState;

  if (trashDetected)
  {
    if (millis() - closeTimer >= CLOSE_DELAY)
    {
      state = READY;
      closeLid();
    }
  }
}

void checkFullBin()
{
  // Nếu đang bảo trì thì chỉ chờ lấy rác xong
  if (state == MAINTENANCE)
  {
    // Đã lấy rác ra
    if (digitalRead(IR_FULL_PIN) == HIGH)
    {
      if (!maintenanceFinished)
      {
        maintenanceFinished = true;
        maintenanceTimer = millis();

        showStatus("CLEAN DONE", "Closing Soon");

        Serial.println("Cleaning Finished");
      }

      // Chờ thêm 5 giây
      if (millis() - maintenanceTimer >= MAINTENANCE_DELAY)
      {

        trashCount = 0;

        Serial.print("Trash Count Reset = ");
        Serial.println(trashCount);
  
        state = READY;

        closeLid();

        ERa.virtualWrite(V7, 0);

        maintenanceFinished = false;

        Serial.println("Maintenance Complete");
      }
    }
    else
    {
      // Vẫn còn rác che cảm biến
      maintenanceFinished = false;
    }

    return;
  }

  // Chưa bảo trì -> kiểm tra đầy
  if (digitalRead(IR_FULL_PIN) == LOW)
  {
    if (!fullChecking)
    {
      fullChecking = true;
      fullTimer = millis();
    }

    if (millis() - fullTimer >= FULL_DELAY)
    {
      if (state != FULL)
      {
        state = FULL;

        fullChecking = false;

        lidServo.write(CLOSE_ANGLE);

        showStatus("WARNING", "BIN FULL");

        updateLED();

        Serial.println("Bin Full");
      }
    }
  }
  else
  {
    fullChecking = false;
  }
}

void updateLED()
{
  switch (state)
  {
  case READY:
  case WAITING_TRASH:
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
    break;

  case FULL:
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    break;

  case MAINTENANCE:
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, LOW);
    break;
  }
}
/*==========================
  HC-SR04
==========================*/

float readDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, ULTRASONIC_TIMEOUT);

  if (duration == 0)
    return -1;

  return duration * 0.0343 / 2.0;
}

/*==========================
  Dashboard
==========================*/

void updateDashboard()
{
  ERa.virtualWrite(V0, distanceCM);                     // HC-SR04
  ERa.virtualWrite(V1, state == WAITING_TRASH ? 1 : 0); // Servo
  ERa.virtualWrite(V2, state == FULL ? 1 : 0);          // IR Full
  ERa.virtualWrite(V3, digitalRead(IR_TRASH_PIN));      // IR Trash
  ERa.virtualWrite(V4, (int)state);                     // Sẽ cải tiến ở bước sau
  ERa.virtualWrite(V5, trashCount);
  ERa.virtualWrite(V6, state == FULL ? 1 : 0);
  ERa.virtualWrite(V7, state == MAINTENANCE ? 1 : 0);
}

/*==========================
  Timer
==========================*/

void timerEvent()
{
  distanceCM = readDistance();

  checkFullBin();

  checkVisitor();

  checkTrash();

  updateDashboard();

  Serial.print("Distance: ");
  Serial.println(distanceCM);
}

/*==========================
  ERa
==========================*/

ERA_CONNECTED()
{
  Serial.println("ERa Connected");
}

ERA_DISCONNECTED()
{
  Serial.println("ERa Disconnected");
}

ERA_WRITE(V7)
{
  int value = param.getInt();

  if (value != 1)
    return;

  if (state != FULL)
    return;

  state = MAINTENANCE;

  lidServo.write(OPEN_ANGLE);

  showStatus("MAINTENANCE", "Cleaning");

  updateLED();

  ERa.virtualWrite(V7, 1);

  Serial.println("Maintenance Mode");
}

/*==========================
  Setup
==========================*/

void setup()
{
  Serial.begin(115200);

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("OLED ERROR");

    while (1)
      ;
  }

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(IR_TRASH_PIN, INPUT);
  pinMode(IR_FULL_PIN, INPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  lidServo.attach(SERVO_PIN);
  lidServo.write(CLOSE_ANGLE);

  updateLED();

  showStatus("SMART BIN", "System Ready");

  ERa.setModbusClient(mbTcpClient);

  ERa.setScanWiFi(true);

  ERa.begin(ssid, pass);

  ERa.addInterval(1000L, timerEvent);
}

/*==========================
  Loop
==========================*/

void loop()
{
  ERa.run();
}