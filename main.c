// HC-SR04 Ultrasonic Sensor
// Pins: VCC → 5V, GND → GND, TRIG → Pin 9, ECHO → Pin 10

const int trigPin = 9;
const int echoPin = 10;
const int ledPin = 8;

const int frequency = 10;
const int period = 1000 / frequency;

const float decay = 0.8;

const int n = 20;

float prevDistance;
float openDistance;
float closeDistance;

float readings[n];

float readUltrasonic() {
  long duration;
  float distanceCm;

  // Clear the TRIG pin
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // Send a 10µs HIGH pulse to TRIG
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Read the ECHO pin (returns pulse duration in microseconds)
  duration = pulseIn(echoPin, HIGH);

  // Calculate distance
  // Speed of sound = 343 m/s = 0.0343 cm/µs
  // Divide by 2 because pulse travels TO object and BACK
  distanceCm = (duration * 0.0343) / 2;
  return distanceCm;
}

// Statistical Properties
float mean(float* sequence, int size) {
  float mean = 0;
  for (int i = 0; i < size; i++) {
    mean += (float) sequence[i] / (float) size;
  }
  return mean;
}

float sd(float* sequence, int size, float mean) {
  float sd = 0;
  for (int i = 0; i < size; i++) {
    float diff = sequence[i] - mean;
    sd += (diff * diff) / (float) size;
  }
  return sqrt(sd);
}

float sd(float* sequence, int size) {
  return sd(sequence, size, mean(sequence, size));
}


void setup() {
  // Set Ports
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);

  // Reads Open Door Data
  int i = 0;
  for (; i < n; i++) {
    readings[i] = readUltrasonic();
    delay(period);
  }
  openDistance = mean(readings, n);

  // Lights LED
  digitalWrite(ledPin, HIGH);

  // Reads Closed Door Data - requires low standard deviation and meaningful difference in mean
  while (
    openDistance - (closeDistance = mean(readings, n)) < 30 ||
    sd(readings, n, closeDistance) > 3
  ) {
    readings[++i % n] = readUltrasonic();
    delay(period);
  }

  prevDistance = readings[i % n];
}


void loop() {
  float distance = readUltrasonic();
  prevDistance = (decay * prevDistance) + (1 - decay) * distance;

  float distToOpen = prevDistance - openDistance;
  distToOpen = (distToOpen > 0) ? distToOpen : -distToOpen;

  float distToClose = prevDistance - closeDistance;
  distToClose = (distToClose > 0) ? distToClose : -distToClose;

  if (distToOpen < distToClose) {
    digitalWrite(ledPin, LOW);
  } else {
    digitalWrite(ledPin, HIGH);
  }

  delay(period);
}
