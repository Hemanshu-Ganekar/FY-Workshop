# 🚜 Gesture-Controlled Forklift Bot

A wireless, gesture-controlled forklift robot built using **ESP8266, ESP32, and MPU6050**, featuring real-time motion control through ESP-NOW communication.

The forklift is operated using a handheld controller. Tilting the controller controls the movement of the robot, while a push button switches between locomotion and forklift operation modes.

The system uses differential drive for navigation and a dedicated motor for the forklift mechanism.

## ✨ Features

- **Gesture-Based Navigation:** Control the forklift by tilting an MPU6050-equipped controller.
- **Dual Operating Modes:** Switch between locomotion and forklift operation using a physical button.
- **Wireless Communication:** ESP-NOW enables direct communication between ESP8266 and ESP32 without an external Wi-Fi router.
- **Differential Drive:** Independent left and right motor control for forward, backward, and turning movements.
- **Dedicated Forklift Control:** Control the lifting mechanism independently.
- **MPU6050 Calibration:** Calibrates the controller's neutral orientation during startup.
- **Deadzone Filtering:** Eliminates unintended movement caused by minor sensor fluctuations.
- **Communication Timeout:** Automatically stops all motors if wireless communication is interrupted.

---

## 🏗️ System Architecture

The system consists of two microcontrollers performing separate tasks.

### 1. Transmitter — ESP8266

The ESP8266 acts as the handheld controller and handles all gesture processing.

**Components:**
- ESP8266
- MPU6050 Accelerometer and Gyroscope
- Push Button

**Responsibilities:**
1. Reads accelerometer data from the MPU6050.
2. Calibrates the sensor to establish the neutral orientation.
3. Calculates the deviation from the calibrated orientation.
4. Converts the tilt values into motor PWM commands.
5. Switches between operating modes using the push button.
6. Transmits motor commands to the ESP32 using ESP-NOW.

### 2. Receiver — ESP32

The ESP32 receives motor commands and controls the forklift hardware.

**Components:**
- ESP32
- L298N Motor Driver
- DC Geared Motors
- Forklift Lifting Mechanism

**Responsibilities:**
1. Receives motor PWM values through ESP-NOW.
2. Extracts individual motor commands from the received packet.
3. Determines motor direction based on the sign of the PWM value.
4. Controls the speed of the left and right drive motors.
5. Controls the forklift lifting motor.
6. Monitors communication and stops all motors if the signal is lost.

---

## 🔌 Hardware Connections

### ESP8266 — Transmitter

| Component | ESP8266 GPIO |
|---|---|
| MPU6050 SDA | GPIO 4 |
| MPU6050 SCL | GPIO 5 |
| Push Button | GPIO 14 |
| MPU6050 I2C Address | 0x68 |

The push button uses `INPUT_PULLUP`, meaning the button is active LOW.

### ESP32 — Receiver

| Motor | Pin | ESP32 GPIO |
|---|---|---|
| Left Drive | IN1 | GPIO 32 |
| Left Drive | IN2 | GPIO 33 |
| Left Drive | ENA | GPIO 25 |
| Right Drive | IN3 | GPIO 26 |
| Right Drive | IN4 | GPIO 27 |
| Right Drive | ENB | GPIO 13 |
| Forklift | IN1 | GPIO 18 |
| Forklift | IN2 | GPIO 19 |
| Forklift | ENA | GPIO 23 |

---

## 📡 Wireless Communication

The project uses ESP-NOW for direct wireless communication between the ESP8266 transmitter and ESP32 receiver.

### Communication Configuration

| Parameter | Value |
|---|---|
| Protocol | ESP-NOW |
| Transmitter | ESP8266 |
| Receiver | ESP32 |
| Wi-Fi Mode | Station |
| Wi-Fi Channel | 1 |
| Receiver MAC Address | `00:70:07:B0:B5:30` |

### Data Packet Structure

Both microcontrollers use the same data structure:

```cpp
struct esp_data_packet {
    int left_motor = 0;
    int right_motor = 0;
    int forklift_motor = 0;
};
```

The packet contains three independent motor commands.

| Field | Description |
|---|---|
| `left_motor` | PWM command for the left drive motor |
| `right_motor` | PWM command for the right drive motor |
| `forklift_motor` | PWM command for the lifting motor |

**Motor command convention:**
- Positive value: Forward motor direction.
- Negative value: Reverse motor direction.
- Zero: Motor stopped.

The transmitter calculates these values, and the receiver executes them.

---

## 🎮 Operating Modes

The forklift operates in two different modes.

### Mode 1: Locomotion Mode

The controller's X and Y tilt values are used to calculate the left and right motor speeds.

The control algorithm uses a differential-drive approach:

```cpp
throttle = get_pwm(axis_y);
steering = get_pwm(axis_x);

left_motor  = throttle + steering;
right_motor = throttle - steering;
```

Both motor commands are constrained between -180 and 180.

**Controls:**

| Controller Movement | Robot Movement |
|---|---|
| Tilt forward | Move forward |
| Tilt backward | Move backward |
| Tilt left | Turn left |
| Tilt right | Turn right |
| Neutral position | Stop |

### Mode 2: Forklift Mode

In this mode, the drive motors are disabled, and the Y-axis controls the forklift motor.

```cpp
left_motor = 0;
right_motor = 0;
forklift_motor = get_pwm(axis_y);
```

**Controls:**

| Controller Movement | Forklift Action |
|---|---|
| Tilt forward | One direction of fork movement |
| Tilt backward | Opposite direction of fork movement |
| Neutral position | Stop lifting motor |

The actual lifting direction depends on the motor wiring.

### Mode Switching

A physical push button connected to GPIO 14 switches between the two modes.

```cpp
current_mode = (current_mode == 1) ? 2 : 1;
```

Every mode transition also sends a zero-motor command to prevent the previous mode's movement commands from carrying over.

---

## 🧠 Gesture Processing

### MPU6050 Calibration

During startup, the transmitter collects 500 sensor samples to calculate the neutral orientation.

The average values become the reference offsets:

```cpp
offset_x = sum_x / count;
offset_y = sum_y / count;
```

Subsequent sensor readings are adjusted using these offsets:

```cpp
axis_x -= offset_x;
axis_y -= offset_y;
```

This allows the controller to establish its own neutral position at startup.

### Deadzone Filtering

A deadzone of `0.122` is implemented to prevent small sensor fluctuations from triggering motor movement.

```cpp
if (abs(axis) < deadzone)
    return 0;
```

### PWM Mapping

The tilt values are converted into motor PWM commands.

```cpp
int pwm = map(
    (int)(abs(axis) * 10000),
    1220,
    115000,
    0,
    180
);
```

The resulting PWM is constrained between 0 and 180, with the sign determining motor direction.

---

## ⚙️ Motor Control

The ESP32 uses the motor driver's direction pins and enable pins to control individual motors.

| Motor Command | IN1 | IN2 |
|---|---|---|
| Positive | HIGH | LOW |
| Negative | LOW | HIGH |
| Zero | LOW | LOW |

Motor speed is controlled using PWM through the enable pins.

The forklift motor has an additional safety constraint:

```cpp
constrain(motor_pwms.forklift_motor, -130, 130);
```

This limits the forklift motor command to a maximum magnitude of 130.

---

## 🛑 Communication Safety

A communication timeout mechanism is implemented on the ESP32.

Every successfully received packet updates the last packet timestamp:

```cpp
last_packet_time = millis();
```

If no packet arrives for more than 500 milliseconds:

```cpp
if (is_connected && millis() - last_packet_time > 500) {
    is_connected = false;
    motor_pwms = {};
    stop_all_motors();
}
```

All three motors are immediately stopped.

This prevents uncontrolled movement if the wireless connection is interrupted.

---

## 🔄 Complete Working Flow

```text
             HANDHELD CONTROLLER
                     |
                     ▼
                  MPU6050
                     |
                     ▼
             Accelerometer Data
                     |
                     ▼
             Neutral Calibration
                     |
                     ▼
              Gesture Processing
                     |
                     ▼
             Deadzone + PWM Mapping
                     |
                     ▼
               Mode Selection
                /          \
               /            \
       LOCOMOTION MODE    FORKLIFT MODE
               \            /
                \          /
                     |
                     ▼
                  ESP8266
                     |
                     ▼
              ESP-NOW PACKET
                     |
                     ▼
                   ESP32
                     |
                     ▼
              Motor Processing
                     |
             ┌───────┴────────┐
             ▼                ▼
        Drive Motors      Fork Motor
             |                |
             ▼                ▼
        Navigation       Fork Operation
```

---

## 🚀 Getting Started

### Hardware Requirements

- ESP8266 development board
- ESP32 development board
- MPU6050 IMU sensor
- L298N motor driver
- DC geared motors
- Forklift lifting mechanism
- Push button
- Battery and suitable power supply
- Jumper wires and robot chassis

### Software Requirements

- Arduino IDE
- ESP8266 Arduino Core
- ESP32 Arduino Core
- MPU6050_light library
- ESP-NOW
- Wire library

### Installation

1. Clone the repository:

```bash
git clone https://github.com/Hemanshu-Ganekar/FY-Workshop/
```

2. Open the transmitter firmware and select the ESP8266 board.

3. Install the `MPU6050_light` library.

4. Upload the transmitter firmware to the ESP8266.

5. Open the receiver firmware and select the ESP32 board.

6. Upload the receiver firmware to the ESP32.

7. Verify that both devices operate on Wi-Fi channel 1.

8. Power the robot and controller.

9. Keep the controller steady during MPU6050 calibration.

10. Start controlling the forklift using gestures.

---

## 🔮 Future Improvements

- PID-based movement stabilization.
- Ultrasonic-based obstacle detection.
- Autonomous navigation and localization.
- Load detection and weight monitoring.
- Closed-loop forklift positioning.
- Battery monitoring and low-voltage protection.
- Improved sensor filtering and gesture calibration.

---

## 🛠️ Technologies Used

| Technology | Application |
|---|---|
| ESP8266 | Gesture processing and transmission |
| ESP32 | Motor control and packet reception |
| MPU6050 | Motion sensing |
| ESP-NOW | Wireless communication |
| L298N | DC motor driving |
| Arduino C++ | Embedded programming |

---

## 👨‍💻 Project Overview

This project demonstrates the integration of embedded systems, inertial sensing, wireless communication, and motor control to develop a gesture-operated material-handling robot.

**Built with ESP8266 + ESP32 + MPU6050.**

---
