#include <PID_v1.h>

// Define the connection pins for L298
const int ENA = 5;    // Enable and speed control for motor (PWM capable pin)
const int IN1 = 6;    // Input pin 1 for L298 to control direction
const int IN2 = 7;    // Input pin 2 for L298 to control direction

// Define the connection pins for HC-SR04
const int TRIG_PIN = 3;   // HC-SR04 Trigger pin
const int ECHO_PIN = 2;   // HC-SR04 Echo pin

// Variables for distance measurement
long duration;
double distance;

// PID parameters and variables
double setPoint = 60.0;   // Desired distance in cm
double input, output;

// Specify the links and initial tuning parameters for the PID
// These are the final, manually-tuned values for best stability
double Kp = 2.0, Ki = 1.0, Kd = 1.0;
PID myPID(&input, &output, &setPoint, Kp, Ki, Kd, DIRECT);

void setup() {
  // Initialize the PID controller
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(0, 255);  // Set output limit corresponding to PWM range for motor

  // Initialize the motor driver pins
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  // Initialize the HC-SR04 sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  Serial.begin(9600);
}

void loop() {
  // Measure distance using ultrasonic sensor
  input = readDistance();

  // Compute PID
  myPID.Compute();

  // Apply the PID output to the motor
  controlMotor(output);

  // Debugging output (Matches Python script parser)
  Serial.print("Set Point: "); Serial.print(setPoint); Serial.print(" cm, ");
  Serial.print("Distance: "); Serial.print(input); Serial.print(" cm, ");
  Serial.print("Output: "); Serial.println(output);
  
  // Wait for a short period to give a controlled PID loop speed
  delay(100);
}

double readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH);
  distance = (duration * 0.0343) / 2; // Calculate the distance
  return distance;
}

void controlMotor(double output) {
  // Simple motor control: forward only
  int adjustedOutput = 255 - output;
  analogWrite(ENA, adjustedOutput); // Control speed
  digitalWrite(IN1, HIGH);  // Set one direction
  digitalWrite(IN2, LOW);   // Disable the other direction
}
