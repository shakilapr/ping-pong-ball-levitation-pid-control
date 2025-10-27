# Ping Pong Ball Levitation (PID Control)

This repository contains the hardware, simulation, and control files for the DMX6305 Modern Control Systems mini-project: "Design and Development of a PID-Controlled Aerodynamic Ping Pong Ball Levitation System".

The system uses an **Arduino UNO** to run a PID control loop, an **HC-SR04 Ultrasonic Sensor** for position feedback, and a **DC Blower Fan** (controlled via an L298 motor driver) to provide the aerodynamic lift necessary to levitate a ping pong ball at a specified setpoint.

---

## Project Objectives

* To construct a PID-controlled system capable of levitating a ping pong ball.
* To optimize the PID parameters for stable and responsive levitation.
* To demonstrate the application of PID controllers in a dynamic control setting.

---

## Hardware & Setup

### System Components

* Arduino UNO
* HC-SR04 Ultrasonic Sensor
* L298 Motor Driver
* 12V DC Blower Fan
* Transparent Vertical (Acrylic) Tube
* Wiring Components

### Physical Diagram

The following diagram illustrates the physical assembly of the project components.

![3D Setup Diagram](figures/system_setup.png)

### Circuit Schematic

The system was wired according to the following Proteus schematic. The HC-SR04 sensor's `TRIG` and `ECHO` pins connect to Arduino digital pins, and the L298N driver's `ENA`, `IN1`, and `IN2` pins control the fan speed.

*(You will need to export Figure 19 from your report and add it to the `figures` folder as `system_schematic.png`)*
![System Schematic](figures/system_schematic.png)

---

## Control System Design & Methodology

The controller was developed by collecting real-world data, identifying a mathematical model of the system (the "plant"), and then tuning a PID controller based on that model.

### 1. Manual Tuning & Data Collection

Initially, the system was manually tuned to find a semi-stable state (P=2.0, I=5.0, D=1.0). This allowed for the collection of initial input/output data using the provided Python script.

### 2. Method 1: Indirect Continuous Model (Indirect Method)

The collected data was imported into the **MATLAB System Identification Toolbox**. A 2nd-order continuous-time transfer function (`tf3`) was identified as a good fit for the plant.

**Identified Plant Transfer Function ($G_p(s)$):**
$$
G_p(s) = \frac{6.703s + 4.614}{s^2 + 7.121s + 4.619}
$$

This transfer function was then used in the `Indirect_Method.slx` Simulink model to tune a continuous PID controller.

![Continuous Block Diagram](figures/continuous_block_diagram.png)

MATLAB's **PID Tuner** tool provided an initial set of gains based on this model.

![PID Tuner (Indirect Method)](figures/pid_tuner_indirect.png)

The simulated scope response for this method is shown below.

![Scope Response (Indirect Method)](figures/scope_response_indirect.png)

### 3. Method 2: Direct PID Tuning (Direct Method)

An alternative method was explored by importing the raw sensor data directly into the PID Tuner app, which can estimate a plant model internally.

![Directly Tuning - Plant Structure](figures/direct_tuning_plant.png)

The tool identified a plant with two real poles.

![Plant Parameters](figures/plant_parameters.png)

This direct tuning method produced a different set of PID gains and a corresponding step response.

![Tuning using PID Tuner (Direct)](figures/pid_tuner_direct.png)

### 4. Method 3: Indirect Discrete Model (Indirect Method)

A third method involved identifying a discrete-time model (`oe241`) from the data and building a discrete control system in the `Direct_Method.slx` Simulink model.

A discrete PID controller was then tuned for this model.

![Discrete Block Diagram & Tuning](figures/discrete_block_diagram_and_tuning.png)

This resulted in the following discrete scope response.

![Scope Response (Direct Method)](figures/scope_response_direct.png)

---

## Repository Code

### Final Arduino Controller

The final code implemented on the Arduino uses manually-adjusted values derived from testing, which provided the most stable real-world performance: **P=2.0**, **I=1.0**, **D=1.0**.

`arduino_controller/arduino_controller.ino`
```cpp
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

```

### Python Data Collection Script

This script was used to read serial data from the Arduino and save it to an `.xlsx` file for analysis in MATLAB.

`data_collection/collect_data.py`
```python
import serial
import pandas as pd
from datetime import datetime

# Serial port parameters
serial_port = 'COM5'  # Change this to your serial port
baud_rate = 9600  # Match this with your Arduino's baud rate

# Connect to serial port
ser = serial.Serial(serial_port, baud_rate)

# Prepare to store the data
data = []  # List to hold the data

try:
    print("Started reading from serial port. Press Ctrl+C to stop.")
    while True:
        line = ser.readline().decode('utf-8').strip()
        
        # Update parsing to match new output format
        if line.startswith("Set Point:"):
            parts = line.split(',')
            set_point = parts[0].split(': ')[1].replace(' cm', '').strip()
            distance = parts[1].split(': ')[1].replace(' cm', '').strip()
            output = parts[2].split(': ')[1].strip()
            
            data.append((datetime.now(), set_point, distance, output))

except KeyboardInterrupt:
    print("
Stopped by user. Saving data...")
    ser.close()

    # Update DataFrame to include set point
    df = pd.DataFrame(data, columns=['Timestamp', 'Set Point', 'Distance', 'Output'])
    excel_filename = 'output_data.xlsx'
    df.to_excel(excel_filename, index=False)
    print(f"Data successfully saved to {excel_filename}")

```

---

## Repository Structure

```
/ ping-pong-ball-levitation-pid-control/
├── README.md
│
├── arduino_controller/
│   └── arduino_controller.ino
│
├── data_collection/
│   └── collect_data.py
│
├── figures/
│   ├── system_setup.png
│   ├── system_schematic.png
│   ├── continuous_block_diagram.png
│   ├── pid_tuner_indirect.png
│   └── ... (all other plots)
│
└── matlab_simulation/
    ├── Direct_Method.slx
    ├── Indirect_Method.slx
    ├── SystemIdentification3.sid
    └── output_data.xlsx
```
