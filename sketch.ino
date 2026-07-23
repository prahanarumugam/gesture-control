#include <Servo.h>

Servo myservo;

// --- Pin Definitions ---
#define TRIG_PIN 10
#define ECHO_PIN 11
#define SERVO_PIN 9

// --- Filter Settings ---
#define NUM_READINGS 5
#define SENSOR_TIMEOUT 30000

// --- Distance Range (cm) ---
#define DIST_MIN 5.0
#define DIST_MAX 30.0

// --- Smoothing ---
#define SMOOTH_FACTOR 0.3

// --- Globals ---
long duration;
float distance;
float filteredDistance = 0;
float smoothedAngle = 90;
int lastAngle = 90;

// Median filter array
float readings[NUM_READINGS];
int readIndex = 0;
bool readingsFilled = false;

// Bubble sort for median
void sortArray(float arr[], int size) {
  for (int i = 0; i < size - 1; i++) {
    for (int j = 0; j < size - i - 1; j++) {
      if (arr[j] > arr[j + 1]) {
        float temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
}

// Take a single ultrasonic reading
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, SENSOR_TIMEOUT);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.034 / 2.0;
}

// Get median-filtered distance
float getFilteredDistance() {
  float raw = readDistance();

  if (raw < 0 || raw > 400) {
    return filteredDistance;
  }

  readings[readIndex] = raw;
  readIndex = (readIndex + 1) % NUM_READINGS;
  if (readIndex == 0) readingsFilled = true;

  int count = readingsFilled ? NUM_READINGS : readIndex;
  if (count == 0) return raw;

  float sorted[NUM_READINGS];
  for (int i = 0; i < count; i++) sorted[i] = readings[i];
  sortArray(sorted, count);

  return sorted[count / 2];
}

void setup() {
  myservo.attach(SERVO_PIN);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.begin(9600);

  delay(1000);

  // --- TEST 1: Servo sweep (0 to 180 and back) ---
  Serial.println("=== TEST 1: Servo Sweep ===");
  Serial.println("Watch if servo moves 0 -> 180 -> 0");

  for (int angle = 0; angle <= 180; angle += 10) {
    myservo.write(angle);
    Serial.print("Angle: ");
    Serial.println(angle);
    delay(300);
  }

  for (int angle = 180; angle >= 0; angle -= 10) {
    myservo.write(angle);
    Serial.print("Angle: ");
    Serial.println(angle);
    delay(300);
  }

  myservo.write(90);
  Serial.println("Sweep done. If servo moved, servo + wiring is OK.\n");

  delay(1000);

  // --- TEST 2: Raw sensor readings ---
  Serial.println("=== TEST 2: Ultrasonic Sensor ===");
  Serial.println("Put your hand in front of the sensor at various distances.\n");
}

void loop() {
  filteredDistance = getFilteredDistance();

  int targetAngle;
  if (filteredDistance <= 0) {
    targetAngle = lastAngle;
  } else if (filteredDistance < DIST_MIN) {
    targetAngle = 180;
  } else if (filteredDistance > DIST_MAX) {
    targetAngle = 0;
  } else {
    targetAngle = map((long)(filteredDistance * 10), (long)(DIST_MIN * 10), (long)(DIST_MAX * 10), 1800, 0) / 10;
  }

  targetAngle = constrain(targetAngle, 0, 180);

  smoothedAngle = smoothedAngle + SMOOTH_FACTOR * (targetAngle - smoothedAngle);
  int finalAngle = (int)smoothedAngle;

  if (finalAngle != lastAngle) {
    myservo.write(finalAngle);
    lastAngle = finalAngle;
  }

  if (filteredDistance > 0) {
    Serial.print(filteredDistance, 1);
    Serial.print(" cm\t\t");
    Serial.print(finalAngle);
    Serial.println(" deg");
  } else {
    Serial.println("No echo - holding position");
  }

  delay(50);
}