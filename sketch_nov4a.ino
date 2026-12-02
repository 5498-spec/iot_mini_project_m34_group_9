const int trigPin = 25;    // GPIO14
const int echoPin = 26;    // GPIO12
const int buzzerPin = 27;  // GPIO15

long duration;
float distance;

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
}

void loop() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    Serial.println("No echo received");
    noTone(buzzerPin);
    delay(200);
  } else {
    distance = duration * 0.0343 / 2;

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");

    if (distance < 20) {
      tone(buzzerPin, 2000);   // ความถี่ 2000 Hz (ตี๊ด)
      delay(100);              // ความยาวเสียง (ms)
      noTone(buzzerPin);

      int gap = map((int)distance, 2, 20, 30, 300);  // ใกล้ = ถี่
      gap = constrain(gap, 30, 300);
      delay(gap);
    } else {
      noTone(buzzerPin);
      delay(200);
    }
  }
}