#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);

// Ball
int ballX = 64;
int ballY = 32;
int ballVX = 2;
int ballVY = 1;

// Paddle
int paddleH = 16;
int leftY = 24;
int rightY = 24;

void setup()
{
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    while (true);
  }
}

void loop()
{
  // AI trái
  leftY = ballY - paddleH / 2;

  // AI phải
  rightY = ballY - paddleH / 2;

  // Giới hạn
  leftY = constrain(leftY, 0, 64 - paddleH);
  rightY = constrain(rightY, 0, 64 - paddleH);

  // Di chuyển bóng
  ballX += ballVX;
  ballY += ballVY;

  // Chạm trên dưới
  if (ballY <= 0 || ballY >= 63)
  {
    ballVY = -ballVY;
  }

  // Paddle trái
  if (ballX <= 4 &&
      ballY >= leftY &&
      ballY <= leftY + paddleH)
  {
    ballVX = -ballVX;
  }

  // Paddle phải
  if (ballX >= 123 &&
      ballY >= rightY &&
      ballY <= rightY + paddleH)
  {
    ballVX = -ballVX;
  }

  // Reset nếu bóng ra ngoài
  if (ballX < 0 || ballX > 127)
  {
    ballX = 64;
    ballY = random(10, 54);

    ballVX = random(0, 2) ? 2 : -2;
    ballVY = random(-2, 3);

    if (ballVY == 0)
      ballVY = 1;
  }

  // Vẽ
  display.clearDisplay();

  // Vạch giữa
  for (int y = 0; y < 64; y += 6)
  {
    display.drawLine(64, y, 64, y + 3, SSD1306_WHITE);
  }

  // Paddle
  display.fillRect(0, leftY, 3, paddleH, SSD1306_WHITE);
  display.fillRect(125, rightY, 3, paddleH, SSD1306_WHITE);

  // Ball
  display.fillCircle(ballX, ballY, 2, SSD1306_WHITE);

  display.display();

  delay(16); // ~60 FPS
}