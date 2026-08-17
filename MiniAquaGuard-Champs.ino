#define BLYNK_TEMPLATE_ID "TMPL6lRPjq8Ra"
#define BLYNK_TEMPLATE_NAME "AquaGuard Mini"
#define BLYNK_AUTH_TOKEN "ouKXq1OeyBwt6kaym5Dgd-GnMT5ZYEuw"

#define REMOTEXY_MODE__WIFI_CLOUD

#include <WiFi.h>
#include <RemoteXY.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <time.h>

#define REMOTEXY_WIFI_SSID "superpower"
#define REMOTEXY_WIFI_PASSWORD "12121212"
#define REMOTEXY_CLOUD_SERVER "cloud.remotexy.com"
#define REMOTEXY_CLOUD_PORT 6376
#define REMOTEXY_CLOUD_TOKEN "1c5251ffa6cdb1877cb9564048f59773"

#pragma pack(push, 1)

uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] = {
  255,2,0,0,0,22,0,19,0,0,0,0,31,1,106,200,1,1,1,0,
  5,23,72,60,60,0,2,26,31
};

struct {
  int8_t joystick_01_x;
  int8_t joystick_01_y;
  uint8_t connect_flag;
} RemoteXY;

#pragma pack(pop)

char ssid[] = "superpower";
char pass[] = "12121212";

#define OLED_SDA 5
#define OLED_SCL 4
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(
  128,
  64,
  &Wire,
  -1
);

#define TDS_PIN 1
#define DHT_PIN 2
#define PH_PIN 14
#define DS18B20_PIN 6
#define TOUCH_PIN 15

#define ENA 7
#define IN1 8
#define IN2 9
#define IN3 10
#define IN4 11
#define ENB 12

#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

OneWire oneWire(DS18B20_PIN);
DallasTemperature waterSensor(&oneWire);

BlynkTimer timer;

float tdsValue = 0;
float airTemperature = 0;
float humidity = 0;
float phValue = 0;
float waterTemperature = 0;

int oledPage = 0;

int lastTouchState = LOW;
unsigned long lastTouchTime = 0;

void stopMotor() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);
}

void moveMotor(int leftMotor, int rightMotor) {

  leftMotor = constrain(leftMotor, -255, 255);
  rightMotor = constrain(rightMotor, -255, 255);

  if (leftMotor > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  }
  else if (leftMotor < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  }
  else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }

  if (rightMotor > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  }
  else if (rightMotor < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  }
  else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }

  ledcWrite(ENA, abs(leftMotor));
  ledcWrite(ENB, abs(rightMotor));
}

void controlRobot() {

  if (!RemoteXY.connect_flag) {
    stopMotor();
    return;
  }

  int x = RemoteXY.joystick_01_x;
  int y = RemoteXY.joystick_01_y;

  int leftMotor = y + x;
  int rightMotor = y - x;

  leftMotor = constrain(leftMotor, -100, 100);
  rightMotor = constrain(rightMotor, -100, 100);

  leftMotor = map(leftMotor, -100, 100, -255, 255);
  rightMotor = map(rightMotor, -100, 100, -255, 255);

  if (abs(x) < 5 && abs(y) < 5) {
    stopMotor();
  }
  else {
    moveMotor(leftMotor, rightMotor);
  }
}

void readSensors() {

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t)) {
    airTemperature = t;
  }

  if (!isnan(h)) {
    humidity = h;
  }

  int tdsADC = analogRead(TDS_PIN);

  float tdsVoltage =
    tdsADC * 3.3 / 4095.0;

  float coefficient =
    1.0 + 0.02 * (airTemperature - 25.0);

  float compensatedVoltage =
    tdsVoltage / coefficient;

  tdsValue =
    (
      133.42 * compensatedVoltage *
      compensatedVoltage *
      compensatedVoltage
      -
      255.86 * compensatedVoltage *
      compensatedVoltage
      +
      857.39 * compensatedVoltage
    ) * 0.5;

  if (tdsValue < 0) {
    tdsValue = 0;
  }

  int phADC = analogRead(PH_PIN);

  float phVoltage =
    phADC * 3.3 / 4095.0;

  phValue =
    7.0 + ((2.50 - phVoltage) / 0.18);

  phValue = constrain(phValue, 0, 14);

  waterSensor.requestTemperatures();

  float waterTemp =
    waterSensor.getTempCByIndex(0);

  if (waterTemp != DEVICE_DISCONNECTED_C) {
    waterTemperature = waterTemp;
  }

  Serial.println();
  Serial.println("======================");

  Serial.print("TDS: ");
  Serial.print(tdsValue, 0);
  Serial.println(" ppm");

  Serial.print("Suhu udara: ");
  Serial.print(airTemperature, 1);
  Serial.println(" C");

  Serial.print("Kelembapan: ");
  Serial.print(humidity, 1);
  Serial.println(" %");

  Serial.print("pH: ");
  Serial.println(phValue, 2);

  Serial.print("Suhu air: ");
  Serial.print(waterTemperature, 1);
  Serial.println(" C");

  updateOLED();
}

void sendToBlynk() {

  Blynk.virtualWrite(V0, tdsValue);
  Blynk.virtualWrite(V1, airTemperature);
  Blynk.virtualWrite(V2, humidity);
  Blynk.virtualWrite(V3, phValue);
  Blynk.virtualWrite(V4, waterTemperature);

  Serial.println();
  Serial.println("----- BLYNK -----");

  Serial.print("TDS: ");
  Serial.print(tdsValue, 0);
  Serial.println(" ppm");

  Serial.print("Suhu: ");
  Serial.print(airTemperature, 1);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity, 1);
  Serial.println(" %");

  Serial.print("pH: ");
  Serial.println(phValue, 2);

  Serial.print("Suhu air: ");
  Serial.print(waterTemperature, 1);
  Serial.println(" C");
}

void updateOLED() {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("AQUAGUARD");

  struct tm timeinfo;

  if (getLocalTime(&timeinfo)) {

    char timeString[6];

    strftime(
      timeString,
      sizeof(timeString),
      "%H:%M",
      &timeinfo
    );

    display.setCursor(91, 0);
    display.print(timeString);
  }

  display.drawLine(
    0,
    10,
    127,
    10,
    SSD1306_WHITE
  );

  if (oledPage == 0) {

    display.setTextSize(1);
    display.setCursor(48, 18);
    display.print("TDS");

    display.setTextSize(3);
    display.setCursor(25, 32);
    display.print(tdsValue, 0);

    display.setTextSize(1);
    display.setCursor(91, 45);
    display.print("ppm");
  }

  else if (oledPage == 1) {

    display.setTextSize(1);
    display.setCursor(35, 18);
    display.print("SUHU UDARA");

    display.setTextSize(3);
    display.setCursor(25, 32);
    display.print(airTemperature, 1);

    display.setTextSize(1);
    display.setCursor(105, 45);
    display.print("C");
  }

  else if (oledPage == 2) {

    display.setTextSize(1);
    display.setCursor(30, 18);
    display.print("KELEMBAPAN");

    display.setTextSize(3);
    display.setCursor(25, 32);
    display.print(humidity, 0);

    display.setTextSize(2);
    display.setCursor(95, 37);
    display.print("%");
  }

  else if (oledPage == 3) {

    display.setTextSize(1);
    display.setCursor(48, 18);
    display.print("pH AIR");

    display.setTextSize(3);
    display.setCursor(30, 32);
    display.print(phValue, 2);
  }

  else {

    display.setTextSize(1);
    display.setCursor(35, 18);
    display.print("SUHU AIR");

    display.setTextSize(3);
    display.setCursor(25, 32);
    display.print(waterTemperature, 1);

    display.setTextSize(1);
    display.setCursor(105, 45);
    display.print("C");
  }

  display.display();
}

void checkTouch() {

  int state = digitalRead(TOUCH_PIN);

  if (state == HIGH && lastTouchState == LOW) {

    if (millis() - lastTouchTime > 400) {

      oledPage++;

      if (oledPage > 4) {
        oledPage = 0;
      }

      updateOLED();

      lastTouchTime = millis();
    }
  }

  lastTouchState = state;
}

void setup() {

  Serial.begin(115200);

  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDR
      )) {

    Serial.println("OLED gagal");

    while (true);
  }

  dht.begin();
  waterSensor.begin();

  pinMode(
    TOUCH_PIN,
    INPUT
  );

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  ledcAttach(
    ENA,
    5000,
    8
  );

  ledcAttach(
    ENB,
    5000,
    8
  );

  stopMotor();

  analogReadResolution(12);

  analogSetPinAttenuation(
    TDS_PIN,
    ADC_11db
  );

  analogSetPinAttenuation(
    PH_PIN,
    ADC_11db
  );

  display.clearDisplay();

  display.setTextColor(
    SSD1306_WHITE
  );

  display.setTextSize(2);

  display.setCursor(10, 5);
  display.println("AQUA");

  display.setCursor(10, 30);
  display.println("GUARD");

  display.display();

  delay(1500);

  RemoteXY_Init();

  Blynk.config(
    BLYNK_AUTH_TOKEN
  );

  Blynk.connect(3000);

  configTime(
    7 * 3600,
    0,
    "pool.ntp.org"
  );

  timer.setInterval(
    2000L,
    readSensors
  );

  timer.setInterval(
    2000L,
    sendToBlynk
  );

  updateOLED();
}

void loop() {

  RemoteXYEngine.handler();

  Blynk.run();

  timer.run();

  checkTouch();

  controlRobot();
}