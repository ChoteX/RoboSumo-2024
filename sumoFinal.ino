const int trigPins[3] = { 13, 27, 33};
const int echoPins[3] = { 14, 25, 35 };

const int ledPins[3] = {18, 19, 32};

const int numSensors = sizeof(trigPins) / sizeof(trigPins[0]);

const int buttonPin = 17;

const int L_IN1 = 23;
const int L_IN2 = 22;
const int R_IN1 = 4;
const int R_IN2 = 16;

const int maxPWM = 255 / 3;

#define SOUND_SPEED 0.034
#define DETECTION_THRESHOLD 30.0

long durations[numSensors];
float distances[numSensors];

unsigned long lastSampleTime = 0;
const unsigned long sampleInterval = 100;  // 1 second

int lastDetectedSensor = -1;  // -1 = none

bool started = false;
unsigned long buttonPressTime = 0;

// Variable to store the adjustable brightness level
int ledBrightness = 2;  // Default brightness is max

void moveLeft() {
  analogWrite(L_IN1, maxPWM / 5);
  analogWrite(L_IN2, 0);

  analogWrite(R_IN1, maxPWM);
  analogWrite(R_IN2, 0);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], ledBrightness);   // LED 0 (Left) brightness
  analogWrite(ledPins[1], 0);     // LED 1 (Center) off
  analogWrite(ledPins[2], 0);     // LED 2 (Right) off
}

void moveForward() {
  analogWrite(L_IN1, maxPWM);  // Left motor forward
  analogWrite(L_IN2, 0);

  analogWrite(R_IN1, maxPWM);  // Right motor forward
  analogWrite(R_IN2, 0);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], 0);   // LED 0 off
  analogWrite(ledPins[1], ledBrightness); // LED 1 (Center) brightness
  analogWrite(ledPins[2], 0);   // LED 2 off
}

void moveRight() {
  analogWrite(L_IN1, maxPWM);
  analogWrite(L_IN2, 0);

  analogWrite(R_IN1, maxPWM / 5);
  analogWrite(R_IN2, 0);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], 0);   // LED 0 off
  analogWrite(ledPins[1], 0);   // LED 1 off
  analogWrite(ledPins[2], ledBrightness); // LED 2 (Right) brightness
}

void spinRight() {
  analogWrite(L_IN1, maxPWM);
  analogWrite(L_IN2, 0);

  analogWrite(R_IN1, 0);
  analogWrite(R_IN2, maxPWM / 2);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], ledBrightness);   // LED 0 fully on (Bright)
  analogWrite(ledPins[1], 0);     // LED 1 off
  analogWrite(ledPins[2], 2*ledBrightness);   // LED 2 fully on (Bright)
}

void spinLeft() {
  analogWrite(L_IN1, 0);
  analogWrite(L_IN2, maxPWM / 2);

  analogWrite(R_IN1, maxPWM);
  analogWrite(R_IN2, 0);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], 2*ledBrightness);   // LED 0 fully on (Bright)
  analogWrite(ledPins[1], 0);     // LED 1 off
  analogWrite(ledPins[2], ledBrightness);   // LED 2 fully on (Bright)
}

void stopMotors() {
  analogWrite(L_IN1, 0);
  analogWrite(L_IN2, 0);
  analogWrite(R_IN1, 0);
  analogWrite(R_IN2, 0);
}

void moveNorthWest() {
  analogWrite(L_IN1, maxPWM / 3);  // Left motor forward
  analogWrite(L_IN2, 0);

  analogWrite(R_IN1, maxPWM);  // Right motor forward
  analogWrite(R_IN2, 0);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], ledBrightness);   // LED 0 fully on (Bright)
  analogWrite(ledPins[1], ledBrightness);   // LED 1 fully on (Bright)
  analogWrite(ledPins[2], 0);     // LED 2 off
}

void moveNorthEast() {
  analogWrite(L_IN1, maxPWM);  // Left motor forward
  analogWrite(L_IN2, 0);

  analogWrite(R_IN1, maxPWM / 3);  // Right motor forward
  analogWrite(R_IN2, 0);

  // Set LED brightness using adjustable value
  analogWrite(ledPins[0], 0);     // LED 0 off
  analogWrite(ledPins[1], ledBrightness);   // LED 1 fully on (Bright)
  analogWrite(ledPins[2], ledBrightness);   // LED 2 fully on (Bright)
}

void callLastDetectedAction() {
  switch (lastDetectedSensor) {
    case 0: spinLeft(); break;
    case 1: moveForward(); break;
    case 2: spinRight(); break;
    default: moveForward(); break;
  }
}

void setup() {
  Serial.begin(115200);

  // Initialize ultrasonic pins
  for (int i = 0; i < numSensors; i++) {
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
    pinMode(ledPins[i], OUTPUT);
  }

  pinMode(L_IN1, OUTPUT);
  pinMode(L_IN2, OUTPUT);
  pinMode(R_IN1, OUTPUT);
  pinMode(R_IN2, OUTPUT);   
  stopMotors();

  // Initialize button pin
  pinMode(buttonPin, INPUT);  // pull-up externally
  Serial.println("Press the button to start...");
  Serial.println("Use the Serial Monitor to adjust LED brightness (0-255).");
}

void adjustLEDsBasedOnDistance() {
  // Example: Adjust LED brightness based on front sensor (index 1)
  int brightness = map(distances[1], 0, 100, 255, 0);  // Map distance to brightness (0-100 cm to 255-0 brightness)
  brightness = constrain(brightness, 0, 255);  // Ensure brightness is between 0 and 255

  analogWrite(ledPins[1], brightness);  // Adjust front LED (LED 1) brightness
}

void loop() {
  if (!started) {
    if (digitalRead(buttonPin) == LOW) {   
      Serial.println("Button pressed. Starting in 5 seconds...");
      buttonPressTime = millis();
      while (millis() - buttonPressTime < 5000) {
        // Wait 5 seconds
      }
      started = true;
      Serial.println("Measurement started.");
    }
    return;  // Do nothing until button is pressed and delay passed
  }

  unsigned long currentTime = millis();
  if (currentTime - lastSampleTime >= sampleInterval) {
    lastSampleTime = currentTime;
    bool detectionMade = false;

    for (int i = 0; i < numSensors; i++) {
      digitalWrite(trigPins[i], LOW);
      delayMicroseconds(2);
      digitalWrite(trigPins[i], HIGH);
      delayMicroseconds(10);
      digitalWrite(trigPins[i], LOW);

      durations[i] = pulseIn(echoPins[i], HIGH);
      distances[i] = durations[i] * SOUND_SPEED / 2;

      Serial.print("Distance ");
      Serial.print(i);
      Serial.print(" (cm): ");
      Serial.println(distances[i]);  // delete after testing
    }

    // Adjust LED brightness based on front sensor
    adjustLEDsBasedOnDistance();

    // Serial input for brightness adjustment
    if (Serial.available() > 0) {
      int inputBrightness = Serial.parseInt();  // Read brightness value from Serial Monitor
      if (inputBrightness >= 0 && inputBrightness <= 255) {
        ledBrightness = inputBrightness;  // Update global brightness value
      }
    }

    if (distances[1] < DETECTION_THRESHOLD && distances[0] < DETECTION_THRESHOLD && distances[2] < DETECTION_THRESHOLD) {
      lastDetectedSensor = 1;
      moveForward();
      detectionMade = true;
    } else if (distances[1] < DETECTION_THRESHOLD && distances[0] < DETECTION_THRESHOLD) {
      lastDetectedSensor = 1;
      moveNorthWest();
      detectionMade = true;
    } else if (distances[1] < DETECTION_THRESHOLD && distances[2] < DETECTION_THRESHOLD) {
      lastDetectedSensor = 1;
      moveNorthEast();
      detectionMade = true;
    } else if (distances[1] < DETECTION_THRESHOLD) {
      lastDetectedSensor = 1;
      moveForward();
      detectionMade = true;
    } else if (distances[0] < DETECTION_THRESHOLD) {
      lastDetectedSensor = 0;
      moveLeft();
      detectionMade = true;
    } else if (distances[2] < DETECTION_THRESHOLD) {
      lastDetectedSensor = 2;
      moveRight();
      detectionMade = true;
    }

    if (!detectionMade) {
      callLastDetectedAction();
    }
  }
}
