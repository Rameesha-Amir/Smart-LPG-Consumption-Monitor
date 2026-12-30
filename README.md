# Smart LPG Consumption Monitoring & Refill Prediction System

An Arduino-based embedded system designed for **Computer Architecture** to track real-time LPG cylinder weight, monitor gas levels, and predict remaining refill days accurately—completely offline and low-cost.

---

## Project Overview
In households, hostels, and small restaurants, sudden LPG outages happen because users rely on guesswork (lifting or shaking the cylinder). This project provides a **non-invasive, real-time monitoring solution** using a load cell platform that tracks gas weight continuously, displays live status on an LCD, alerts users when gas is critically low, and estimates how many days of gas remain based on daily usage.

---

## Key Features
- **Real-Time Weight & Percentage Tracking:** Continuously measures gas weight using a Load Cell and HX711 amplifier.
- **Refill Day Prediction:** Automatically calculates estimated remaining days (`Est: Days`) based on daily consumption rate.
- **3-Level Visual & Audio Alerts:**
  - **Green LED:** HIGH (`>= 9.0g`)
  - **Blue LED:** MODERATE (`2.1g – 8.9g`)
  - **Red LED + Buzzer:** CRITICAL LOW (`<= 2.0g`)
- **One-Touch Tare / Reset Button:** Resets the empty cylinder platform back to `0.0g`.
- **Auto I2C LCD Detection:** Automatically scans and detects the `0x27` or `0x3F` display address.
- **Noise & Drift Filtering:** Includes non-blocking `scale.is_ready()` checks and a `0.3g` deadband to ensure stable readings.

---

## Hardware Components
| Component | Purpose |
| :--- | :--- |
| **Arduino Uno** | Main microcontroller (processes data & controls outputs) |
| **Load Cell (Weight Sensor)** | Measures real-time weight of the cylinder |
| **HX711 Amplifier Module** | Amplifies weak load cell signal & converts it to digital |
| **16x2 I2C LCD Display** | Shows live status, gas %, weight (g), and estimated days |
| **3 LEDs (Green, Blue, Red)** | Visual gas level indication from a distance |
| **Piezo Buzzer** | Audible alert when gas drops to critical low level |
| **Pushbutton (Tare/Reset)** | Zeros/resets the scale when changing cylinders |

---

## Pin Configuration
- **HX711 DT:** Pin `7`
- **HX711 SCK:** Pin `8`
- **Green LED:** Pin `2`
- **Blue LED:** Pin `3`
- **Red LED:** Pin `4`
- **Buzzer:** Pin `5`
- **Tare Button:** Pin `6` (`INPUT_PULLUP`)
- **16x2 I2C LCD:** `SDA` → `A4`, `SCL` → `A5`

---

## Demo Video
- **Project Demo:** [Paste your Google Drive or YouTube Unlisted video link here]

---
**Course:** Computer Architecture  
**Instructor:** Sir Rana Marwat  
**University:** University of Veterinary and Animal Sciences Lahore
