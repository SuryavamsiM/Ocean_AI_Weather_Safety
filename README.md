# Ocean AI: IoT-Based ML-Driven Weather Safety for Fisherman

An IoT-based real-time weather and environmental monitoring system built with the **ESP32 microcontroller** to track temperature, humidity, precipitation, and radiation levels for maritime safety, agriculture, and disaster preparedness.

---

## 📌 Overview
Traditional meteorological stations are expensive and often inaccessible in remote or coastal regions. **Ocean AI** provides a low-cost, modular IoT weather station that collects live environmental metrics, displays them locally on a 16x2 I2C LCD screen, and transmits data over Wi-Fi to cloud platforms (such as ThingSpeak or Blynk) for remote monitoring and early hazard alerts.

---

## ⚙️ System Architecture
```text
[DHT11 + Rain Sensor + Radiation Diode] ──► [ESP32 Microcontroller] ──► [16x2 I2C LCD Display]
                                                      │
                                                      ▼ (Wi-Fi)
                                         [Cloud Platform / ThingSpeak]