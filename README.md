# 🚜 ESP-NOW Forklift Bot

A wireless, motion-controlled forklift robot built using **ESP8266 and ESP32**, featuring MPU6050-based gesture control, ESP-NOW wireless communication, differential motor control, and a motorized lifting mechanism.

The robot is controlled by physically tilting a handheld controller. Its orientation is translated into movement commands and transmitted wirelessly to the receiver mounted on the forklift.

---

## ✨ Features

- **Gesture-Based Control:** Control the forklift by tilting a handheld controller.
- **Wireless Communication:** Uses ESP-NOW for low-latency communication without requiring a Wi-Fi router or internet connection.
- **MPU6050 Integration:** Reads accelerometer and gyroscope data to detect controller orientation.
- **Differential Drive:** Independent control of left and right motors for forward, backward, and turning movements.
- **Motorized Fork Mechanism:** Dedicated motor control for lifting and lowering the forklift.
- **Deadzone Filtering:** Prevents unwanted movement caused by minor sensor fluctuations.
- **Failsafe Mechanism:** Stops the motors if communication is lost for a specified timeout period.

---

## 🏗️ System Architecture

The project consists of two independent microcontroller units.

### 1. Transmitter Unit

**Controller: ESP8266**

The transmitter acts as a handheld gesture controller.

Components:
- ESP8266
- MPU6050 Accelerometer and Gyroscope
- Push Button

Working:
1. MPU6050 continuously measures the controller's orientation.
2. Sensor readings are processed to determine the intended movement.
3. The movement coordinates are packed into a data structure.
4. Data is transmitted to the receiver using ESP-NOW.
5. A physical button provides an additional control input.

### 2. Receiver Unit

**Controller: ESP32**

The receiver is mounted on the forklift.

Components:
- ESP32
- L298N Motor Driver
- DC Gear Motors
- Fork Actuation Mechanism

Working:
1. Receives movement data from the ESP8266.
2. Processes the received coordinates.
3. Maps the coordinates to motor direction and speed.
4. Controls the drive motors independently.
5. Controls the fork mechanism through dedicated motor outputs.
6. Stops the motors if communication times out.

---

## 🔌 Hardware Connections

### Transmitter (ESP8266)

| Component | ESP8266 Pin |
|---|---|
| MPU6050 SDA | GPIO 4 |
| MPU6050 SCL | GPIO 5 |
| Control Button | GPIO 14 |
| MPU6050 Address | 0x68 |

### Receiver (ESP32)

| Component | ESP32 Pin |
|---|---|
| Motor 1 IN1 | GPIO 32 |
| Motor 1 IN2 | GPIO 33 |
| Motor 1 ENA | GPIO 25 |
| Motor 2 IN3 | GPIO 26 |
| Motor 2 IN4 | GPIO 27 |
| Motor 2 ENB | GPIO 13 |
| Fork Motor X1 | GPIO 18 |
| Fork Motor X2 | GPIO 19 |
| Fork Motor Enable | GPIO 23 |

**Note:** Ensure that the motor driver and microcontroller share a common ground. Motors should be powered through an appropriate external power supply rather than directly from the ESP32.

---

## 📡 Wireless Communication

The project uses ESP-NOW, a connectionless wireless communication protocol supported by ESP microcontrollers.

### Communication Configuration

| Parameter | Value |
|---|---|
| Protocol | ESP-NOW |
| Wi-Fi Channel | 1 |
| Receiver MAC | `00:70:07:B0:B5:30` |
| Transmitter | ESP8266 |
| Receiver | ESP32 |

### Data Packet Structure

The transmitter sends the following structure:

```cpp
struct Packet {
    float x;
    float y;
    bool button;
};
```

| Field | Description |
|---|---|
| x | Horizontal movement input |
| y | Vertical movement input |
| button | Additional button state |

The receiver interprets these values to determine the required motor movements.

---

## ⚙️ Control Parameters

The receiver uses configurable parameters to control motor behavior.

| Parameter | Value | Description |
|---|---:|---|
| MotSpeed | 250 | Drive motor speed |
| ForkSpeed | 200 | Fork motor speed |
| K | 10 | Control scaling factor |
| DEADZONE | 1.5 | Minimum movement threshold |
| TIMEOUT | 500 ms | Communication timeout |

These parameters can be adjusted to tune responsiveness, movement speed, and stability.

---

## 🔄 Working Principle

The complete control pipeline:

```text
       HANDHELD CONTROLLER
              |
              ▼
         MPU6050 IMU
              |
              ▼
      Sensor Data Processing
              |
              ▼
       Movement Calculation
              |
              ▼
         ESP8266
              |
              |
         ESP-NOW
        Wireless Link
              |
              ▼
           ESP32
              |
              ▼
       Packet Processing
              |
       ┌──────┴──────┐
       ▼             ▼
   Drive Motors   Fork Motor
       |             |
       ▼             ▼
   Navigation    Fork Movement
```

### Movement Control

The controller's tilt determines the robot's movement.

- Tilt forward → Forward movement
- Tilt backward → Reverse movement
- Tilt left → Left movement
- Tilt right → Right movement
- Return to neutral → Motors stop

The deadzone ensures that small accidental movements do not trigger the motors.

---

## 🛑 Safety Mechanism

A communication timeout mechanism is implemented on the receiver.

If no valid packet is received within **500 milliseconds**, the receiver stops the motors.

This prevents the robot from continuing to move using outdated control commands when the wireless connection is interrupted.

---

## 🚀 Getting Started

### Requirements

**Hardware**
- ESP8266 development board
- ESP32 development board
- MPU6050 IMU
- L298N motor driver
- DC geared motors
- Fork lifting mechanism
- Battery and power supply
- Connecting wires and chassis

**Software**
- Arduino IDE
- ESP8266 board package
- ESP32 board package
- ESP-NOW support
- Wire library

### Installation

1. Clone the repository:

```bash
git clone https://github.com/Hemanshu-Ganekar/FY-Workshop/
cd forklift-bot
```

2. Open the transmitter code in Arduino IDE.

3. Configure the ESP8266 board and upload the transmitter firmware.

4. Open the receiver code.

5. Configure the ESP32 board and upload the receiver firmware.

6. Ensure both devices use the same Wi-Fi channel.

7. Verify the receiver MAC address configured in the transmitter.

8. Power both units and begin controlling the forklift.

---

## 🔮 Future Improvements

- Implement PID-based movement stabilization.
- Add ultrasonic sensors for obstacle detection.
- Introduce autonomous navigation.
- Add load detection and weight monitoring.
- Implement closed-loop fork positioning.
- Add battery voltage monitoring.
- Improve gesture calibration and movement sensitivity.

---

## 🛠️ Technologies Used

| Technology | Purpose |
|---|---|
| ESP8266 | Wireless transmitter |
| ESP32 | Robot controller |
| MPU6050 | Motion and orientation sensing |
| ESP-NOW | Wireless communication |
| L298N | DC motor control |
| Arduino C++ | Embedded firmware |

---

## 👨‍💻 Project

Developed as an embedded systems and robotics project, exploring wireless communication, inertial sensing, motor control, and gesture-based human-robot interaction.

**Built with ESP32, ESP8266, and a lot of robotics experimentation.** 🚀
