#include <Arduino.h>

const int B = 18;
const int G = 19;
const int R = 21;

void setColor(int r, int g, int b)
{
  ledcWrite(0, r);
  ledcWrite(1, g);
  ledcWrite(2, b);
}

void setup()
{
  ledcSetup(0, 5000, 8);
  ledcSetup(1, 5000, 8);
  ledcSetup(2, 5000, 8);

  ledcAttachPin(R, 0);
  ledcAttachPin(G, 1);
  ledcAttachPin(B, 2);
}

void loop()
{
  // Đỏ -> Vàng
  for (int i = 0; i <= 255; i++)
  {
    setColor(255, i, 0);
    delay(2);
  }

  // Vàng -> Xanh lá
  for (int i = 255; i >= 0; i--)
  {
    setColor(i, 255, 0);
    delay(2);
  }

  // Xanh lá -> Xanh dương
  for (int i = 0; i <= 255; i++)
  {
    setColor(0, 255, i);
    delay(2);
  }

  // Xanh dương nhạt -> Xanh dương
  for (int i = 255; i >= 0; i--)
  {
    setColor(0, i, 255);
    delay(2);
  }

  // Xanh dương -> Tím
  for (int i = 0; i <= 255; i++)
  {
    setColor(i, 0, 255);
    delay(2);
  }

  // Tím -> Đỏ
  for (int i = 255; i >= 0; i--)
  {
    setColor(255, 0, i);
    delay(2);
  }
}