# 🤖 KIVO — ESP32-S3 Autonomous & AI Companion Robot (52+ Features Roadmap)

![Platform](https://img.shields.io/badge/Platform-ESP32--S3-blue?style=for-the-badge&logo=espressif)
![Language](https://img.shields.io/badge/Language-C%2B%2B%20%2F%20Arduino-00979D?style=for-the-badge&logo=arduino)
![Status](https://img.shields.io/badge/Status-Active%20Development-success?style=for-the-badge)
![License](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)

**KIVO** is a compact, low-cost autonomous AI companion robot powered by the **ESP32-S3**. Designed, wired, and programmed independently on a smartphone using **ArduinoDroid**, KIVO goes beyond basic movement—it is engineered as a personal home companion with **52+ planned features**, expressive OLED animations, synthesized audio, and physical autonomy.

> *"Built from scratch with curiosity, grit, and a smartphone."* — **Kartik** (Class 11 Student & Maker, Udaipur, India)

---

## 🌟 Vision & 52+ Features Showcase

KIVO is being developed in modular stages to support both **offline standalone autonomy** and **online AI intelligence**:

- **🛡️ Guard / Patrol Mode:** Spins in place to scan the room and reacts when someone enters.
- **🏆 Victory Mode & Expressions:** Celebrates with happy eyes, blinking animations, and custom sound cues.
- **🙏 Family Greeting Mode:** Recognizes moments to greet family warmly (*"Namaste Papa ji"*, *"Namaste Mummy ji"*).
- **👋 Personal Identity:** Calls its creator **"Kartik Bhai"** with friendly interactive tones.
- **📚 Study Buddy Mode:** Helps with Class 11 Science & Maths practice (including trigonometry questions and study reminders).
- **😂 Friend Prank Mode:** Triggers playful spins, surprise sirens, and reactions to prank friends.
- **👏 Standalone Clap Control:** Offline sound triggers (`1 Clap` = Move/Stop, `2 Claps` = Dance) via the INMP441 microphone.
- **🚧 Obstacle & Wall Detection:** Real-time IR sensor stops before walls, triggers `ALERT` eyes, backs up, and turns automatically.
- *(...expanding toward the complete 52+ feature suite with on-device wake words and cloud AI!)*

---

## 🛠️ Hardware & Exact GPIO Pin Mapping

| Module | Function | Pin | ESP32-S3 GPIO |
| :--- | :--- | :---: | :---: |
| **L298N Motor Driver** | Left/Right Motors | IN1 / IN2 | `GPIO 47` / `GPIO 48` |
| **L298N Motor Driver** | Left/Right Motors | IN3 / IN4 | `GPIO 14` / `GPIO 21` |
| **SH1106 OLED (128×64)** | I2C Display (`400kHz`) | SDA / SCL | `GPIO 1` / `GPIO 2` |
| **MAX98357A Amplifier** | I2S Speaker (TX) | BCLK / LRC / DIN | `GPIO 5` / `GPIO 6` / `GPIO 7` |
| **INMP441 Microphone** | I2S Mic (RX) | SCK / WS / SD | `GPIO 15` / `GPIO 16` / `GPIO 17` |
| **IR Obstacle Sensor** | Wall / Cliff Detection | OUT | `GPIO 4` |

*(Hardware Tip: Tie INMP441 `L/R` securely to `GND` and use a rigid common `GND` hub to isolate motor noise from microphone readings.)*

---

## 🗺️ Development Roadmap

- [x] **Phase 1 — Core Hardware & Locomotion:** L298N wiring, SH1106 OLED eye engine, MAX98357A I2S audio synthesis.
- [x] **Phase 2 — Autonomous Clap & IR Mode:** Offline clap triggers, IR wall avoidance, non-blocking eye blinking.
- [ ] **Phase 3 — Noise Isolation & Calibration:** Rigid common-GND hub, dynamic noise threshold tuning, motor-vibration filtering.
- [ ] **Phase 4 — Personality Modes (52+ Suite):** Offline Guard/Patrol routines, Victory & Prank animations, Family Greeting scripts.
- [ ] **Phase 5 — Cloud AI & Voice Upgrade:** Gemini API integration for Study Buddy Q&A, wake-word detection, and TTS responses.

---

## 📄 License
Open-source under the **MIT License**. Built to inspire young makers!

