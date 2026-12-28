
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int TRIG_PIN = 25;
const int ECHO_PIN = 26;
const int GREEN_LED = 32;
const int YELLOW_LED = 18;
const int RED_LED = 19;
const int BUZZER_PIN = 27;

const int BUZZER_FREQ = 2000;
const int BUZZER_VOL = 30;
const int BUZZER_CH = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long buzzerTimer = 0;
bool buzzerState = false;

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

  setLeds(LOW, LOW, LOW);
}


void loop() {
  float distance = readDistance();

  lcd.setCursor(0, 0);
  lcd.print("Distance:       ");
  lcd.setCursor(0, 1);

  if (distance < 0) {
    setLeds(LOW, LOW, LOW);
    buzzer(false);
    buzzerState = false;
    buzzerTimer = millis();

    lcd.print("Out of range    ");
    Serial.println("Out of range");
  }
  else {
    if (distance <= 20) {
      setLeds(LOW, LOW, HIGH);
      buzzer(true);
      buzzerState = true;
      buzzerTimer = millis();
    }
    else if (distance <= 40) {
      setLeds(LOW, HIGH, LOW);

      if (millis() - buzzerTimer >= 100) {
        buzzerTimer = millis();
        buzzerState = !buzzerState;
      }

      buzzer(buzzerState);
    }
    else {
      setLeds(HIGH, LOW, LOW);
      buzzer(false);
      buzzerState = false;
      buzzerTimer = millis();
    }

    lcd.print(distance, 1);
    lcd.print(" cm          ");

    Serial.println(distance);
  }

  delay(50);
}

