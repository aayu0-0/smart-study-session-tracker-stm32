# 📚 Smart Study Session Tracker (STM32 + FreeRTOS)

## 🚀 Overview

The Smart Study Session Tracker is a real-time embedded system built on **STM32F401** using **HAL drivers and FreeRTOS**.
It detects user presence using an ultrasonic sensor and tracks study sessions through a structured **Finite State Machine (FSM)**.

The system automatically manages user states such as studying, taking breaks, and inactivity, providing real-time feedback via UART logging.

---

## 🧠 Key Features

* ⏱️ Real-time multitasking using FreeRTOS
* 🔄 Finite State Machine (FSM) for session control
* 📡 Ultrasonic-based presence detection
* 🧹 Signal conditioning to filter noisy sensor data
* 📊 Accurate time tracking using `HAL_GetTick()`
* 🖥️ UART-based logging for real-time monitoring
* 🔗 Queue-based inter-task communication

---

## 🏗️ System Architecture

```
Sensor Task  →  Queue  →  FSM Task  →  Queue  →  Logger Task
```

### 🔹 Task Responsibilities

* **Sensor Task**: Reads distance and detects presence
* **FSM Task**: Handles state transitions and session logic
* **Logger Task**: Outputs system events via UART

---

## 🔄 Finite State Machine

The system operates using four states:

```
IDLE → ACTIVE → INACTIVE → FINISHED
```

### 🟢 ACTIVE

User is present and studying

### 🟡 INACTIVE

User temporarily away

### 🔴 FINISHED

Session completed (goal reached or long absence)

### ⚪ IDLE

Waiting for session start

---

## ⚙️ Hardware Components

* STM32F401CCU6 Microcontroller
* HC-SR04 Ultrasonic Sensor
* FTDI UART Interface (for logging)

---

## 🧩 Software Stack

* STM32 HAL (Hardware Abstraction Layer)
* FreeRTOS (CMSIS-RTOS v2)
* Embedded C

---

## 📡 Working Principle

1. The ultrasonic sensor measures distance to detect user presence
2. Raw readings are filtered using signal conditioning (multi-sample validation)
3. Presence data is sent to the FSM via RTOS queue
4. FSM updates session state based on user activity and time
5. Logger task prints system events over UART

---

## ⏱️ Timing & Precision

* Hardware Timer (TIM2) configured at **1 MHz**
* Microsecond-level delay for accurate ultrasonic measurement
* System time tracking using `HAL_GetTick()` (millisecond resolution)

---

## 📊 Example Output

```
[  12345 ms] SESSION STARTED
[  45678 ms] USER LEFT
[  60000 ms] BREAK STARTED
[ 120000 ms] SESSION COMPLETED
```

---

## 🧪 Concepts Demonstrated

* Real-Time Operating Systems (RTOS)
* Task scheduling and prioritization
* Inter-task communication using queues
* Finite State Machine (FSM) design
* Embedded signal conditioning
* Hardware timer usage
* Modular embedded system architecture

---

## 📂 Project Structure

```
Core/
Drivers/
Middleware/
Inc/
Src/

README.md
.gitignore
```

---

## 🚀 Future Improvements

* 🔄 DMA-based UART logging (non-blocking)
* ⚡ Interrupt-driven sensor measurement
* 🔋 Low-power sleep modes
* 📱 Wireless connectivity (BLE/WiFi)
* 📈 Data logging and analytics

---

## 🧑‍💻 Author

**Aayush Sardana**
Embedded Systems Enthusiast

---

## ⭐ Why This Project Matters

This project demonstrates **real-world embedded system design**, combining:

* Hardware interfacing
* Real-time software architecture
* Signal processing
* Structured state-based control

It reflects practical skills required in **embedded firmware and systems engineering roles**.

---
