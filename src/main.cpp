#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

#define PIN_SDA   8
#define PIN_SCL   9
#define PIN_SERVO 2
#define PIN_TRIG  3
#define PIN_ECHO  4

#define MAX_RANGE_CM 45

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

int distHistory[181];

void writeServoAngle(int angle) {
  angle = constrain(angle, 0, 180);
  uint32_t pulseUs = map(angle, 0, 180, 500, 2400);
  uint32_t duty = (pulseUs * 65535UL) / 20000UL;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_SERVO, duty);
#else
  ledcWrite(0, duty);
#endif
}

int measureDistanceCM() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 6000);
  if (duration == 0) {
    return -1;
  }
  int distance = duration * 0.034 / 2;
  return distance;
}

void drawRadarScreen(int currentAngle, int currentDist) {
  display.clearDisplay();

  bool hasObject = (currentDist > 0 && currentDist <= MAX_RANGE_CM);

  display.setTextSize(1);
  if (hasObject) {
    display.fillRect(0, 0, 44, 11, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(3, 2);
    display.print("OBJECT");
  } else {
    display.drawRect(0, 0, 44, 11, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(7, 2);
    display.print("CLEAR");
  }

  display.setTextColor(SSD1306_WHITE);
  display.setCursor(48, 2);
  display.print(currentAngle);
  display.print((char)247);

  display.setCursor(82, 2);
  if (hasObject) {
    display.print(currentDist);
    display.print("cm");
  } else {
    display.print("---cm");
  }

  display.drawLine(0, 12, SCREEN_WIDTH, 12, SSD1306_WHITE);

  int cx = 64;
  int cy = 63;
  int maxRadius = 48;

  for (int r = 16; r <= maxRadius; r += 16) {
    for (int a = 0; a <= 180; a += 3) {
      float rad = a * PI / 180.0;
      int x = cx + cos(rad) * r;
      int y = cy - sin(rad) * r;
      display.drawPixel(x, y, SSD1306_WHITE);
    }
  }

  display.drawLine(cx - maxRadius, cy, cx + maxRadius, cy, SSD1306_WHITE);
  for (int a = 30; a <= 150; a += 30) {
    float rad = a * PI / 180.0;
    for (int step = 8; step < maxRadius; step += 6) {
      display.drawPixel(cx + cos(rad) * step, cy - sin(rad) * step, SSD1306_WHITE);
    }
  }

  for (int a = 0; a <= 180; a += 2) {
    int d = distHistory[a];
    if (d > 0 && d <= MAX_RANGE_CM) {
      float rad = a * PI / 180.0;
      int objR = map(d, 0, MAX_RANGE_CM, 4, maxRadius);
      int ox = cx + cos(rad) * objR;
      int oy = cy - sin(rad) * objR;
      display.fillCircle(ox, oy, 2, SSD1306_WHITE);
    }
  }

  float sweepRad = (180 - currentAngle) * PI / 180.0;
  int sx = cx + cos(sweepRad) * maxRadius;
  int sy = cy - sin(sweepRad) * maxRadius;
  display.drawLine(cx, cy, sx, sy, SSD1306_WHITE);

  int trailAngle = constrain(180 - currentAngle + 3, 0, 180);
  float trailRad = trailAngle * PI / 180.0;
  display.drawLine(cx, cy, cx + cos(trailRad) * (maxRadius - 2), cy - sin(trailRad) * (maxRadius - 2), SSD1306_WHITE);

  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  for (int i = 0; i <= 180; i++) {
    distHistory[i] = -1;
  }

  Wire.begin(PIN_SDA, PIN_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("Khong tim thay man hinh OLED SSD1306!");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(18, 28);
    display.print("RADAR SYSTEM INIT");
    display.display();
    delay(800);
  }

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_SERVO, 50, 16);
#else
  ledcSetup(0, 50, 16);
  ledcAttachPin(PIN_SERVO, 0);
#endif

  writeServoAngle(90);
  delay(300);
}

void loop() {
  for (int angle = 15; angle <= 165; angle += 2) {
    writeServoAngle(angle);
    delay(25);
    int dist = measureDistanceCM();
    distHistory[180 - angle] = dist;
    drawRadarScreen(angle, dist);
  }

  for (int angle = 165; angle >= 15; angle -= 2) {
    writeServoAngle(angle);
    delay(25);
    int dist = measureDistanceCM();
    distHistory[180 - angle] = dist;
    drawRadarScreen(angle, dist);
  }
}
