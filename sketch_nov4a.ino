#define BLYNK_TEMPLATE_ID "TMPL6GVqSlHeU"
#define BLYNK_TEMPLATE_NAME "iot"
#define BLYNK_AUTH_TOKEN "gpzJSQbn9prKci1JBL8-ANZC5rIWq6Ex"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <TM1637Display.h>
#include <math.h>

char ssid[] = "Ping Ping 2.4G";
char pass[] = "andthegang";

const int TRIG_PIN = 25;
const int ECHO_PIN = 26;
const int GREEN_LED = 32;
const int YELLOW_LED = 16;
const int RED_LED = 17;
const int BUZZER_PIN = 27;

const int CLK = 19;
const int DIO = 18;

const int BUZZER_FREQ = 2000;
const int BUZZER_VOL = 30;
const int BUZZER_CH = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);
TM1637Display display(CLK, DIO);

BlynkTimer timer;

unsigned long buzzerTimer = 0;
bool buzzerState = false;

float currentDistance = -1;
String currentStatus = "Starting";

void buzzer(bool on) {
  int duty = on ? BUZZER_VOL : 0;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(BUZZER_PIN, duty);
#else
  ledcWrite(BUZZER_CH, duty);
#endif
}

void setLeds(int g, int y, int r) {
  digitalWrite(GREEN_LED, g);
  digitalWrite(YELLOW_LED, y);
  digitalWrite(RED_LED, r);
}

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) return -1;

  return duration * 0.0343 / 2;
}

void sendToBlynk() {
  if (Blynk.connected()) {
    if (currentDistance >= 0 && currentDistance <= 400) {
      Blynk.virtualWrite(V0, currentDistance);
    }

    Blynk.virtualWrite(V1, currentStatus);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(BUZZER_PIN, BUZZER_FREQ, 8);
#else
  ledcSetup(BUZZER_CH, BUZZER_FREQ, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
#endif

  buzzer(false);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  display.setBrightness(7);
  display.clear();

  setLeds(LOW, LOW, LOW);

  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Water Monitor");

  timer.setInterval(500L, sendToBlynk);
}

void loop() {
  Blynk.run();
  timer.run();

  currentDistance = readDistance();

  lcd.setCursor(0, 0);
  lcd.print("Distance:       ");
  lcd.setCursor(0, 1);

  if (currentDistance < 0 || currentDistance > 400) {
    setLeds(LOW, LOW, LOW);
    buzzer(false);

    buzzerState = false;
    buzzerTimer = millis();

    currentStatus = "Out of range";

    lcd.print("Out of range    ");
    display.clear();

    Serial.println("Out of range");
  }
  else {
    display.showNumberDec((int)round(currentDistance), false, 4, 0);

    if (currentDistance <= 20) {
      setLeds(LOW, LOW, HIGH);

      buzzer(true);
      buzzerState = true;
      buzzerTimer = millis();

      currentStatus = "Danger";
    }
    else if (currentDistance <= 40) {
      setLeds(LOW, HIGH, LOW);

      if (millis() - buzzerTimer >= 100) {
        buzzerTimer = millis();
        buzzerState = !buzzerState;
      }

      buzzer(buzzerState);

      currentStatus = "Warning";
    }
    else {
      setLeds(HIGH, LOW, LOW);

      buzzer(false);
      buzzerState = false;
      buzzerTimer = millis();

      currentStatus = "Safe";
    }

    lcd.print(currentDistance, 1);
    lcd.print(" cm          ");

    Serial.print("Distance: ");
    Serial.print(currentDistance);
    Serial.println(" cm");
  }

  delay(50);
}
