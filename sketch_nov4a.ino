#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pins
const int TRIG_PIN   = 25;
const int ECHO_PIN   = 26;   // use a voltage divider (ECHO is 5V)
const int GREEN_LED  = 32;
const int YELLOW_LED = 35;
const int RED_LED    = 34;
const int BUZZER_PIN = 27;

// Buzzer
const int BUZZER_FREQ = 2000;  // tone in Hz
const int BUZZER_VOL  = 30;    // 0 = silent, 128 = loudest
const int BUZZER_CH   = 0;     // only used by ESP32 core 2.x

LiquidCrystal_I2C lcd(0x27, 16, 2);  // if the text doesn't show, try 0x3F

void buzzer(bool on) {
  int duty = on ? BUZZER_VOL : 0;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(BUZZER_PIN, duty);
#else
  ledcWrite(BUZZER_CH, duty);
#endif
}

void setLeds(bool g, bool y, bool r) {
  digitalWrite(GREEN_LED, g);
  digitalWrite(YELLOW_LED, y);
  digitalWrite(RED_LED, r);
}

// Returns distance in cm, or -1 if there is no echo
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

  Wire.begin(21, 22);  // SDA, SCL
  lcd.init();
  lcd.backlight();
}

void loop() {
  float distance = readDistance();

  lcd.setCursor(0, 0);
  lcd.print("Distance:       ");
  lcd.setCursor(0, 1);

  if (distance < 0) {
    setLeds(false, false, false);
    buzzer(false);
    lcd.print("Out of range    ");
    Serial.println("Out of range");
  } else {
    if (distance <= 20) {          // 0-20 cm: red + buzzer
      setLeds(false, false, true);
      buzzer(true);
    } else if (distance <= 40) {   // 20-40 cm: yellow only
      setLeds(false, true, false);
      buzzer(false);
    } else {                       // over 40 cm: green
      setLeds(true, false, false);
      buzzer(false);
    }

    lcd.print(distance, 1);
    lcd.print(" cm          ");
    Serial.println(distance);
  }

  delay(200);
}
