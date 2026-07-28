# 🗳️ Biometric Based Electronic Voting Machine (EVM)

A secure, fingerprint-authenticated electronic voting system built on the **ESP32** microcontroller, with a real-time web dashboard for monitoring and voter verification.

> 🏆 Presented in the **Hardware Demonstration at LOCUS 2026, Pulchowk Campus**.

<p align="center">
  <img src="photos/EVM.jpg" width="600" alt="Biometric EVM Prototype">
</p>

---

## 📖 Overview

Traditional paper-ballot voting suffers from vote duplication, fake voting, slow counting, and human error. This project solves these problems with an embedded voting system that:

- ✅ Verifies every voter using an **R307 fingerprint sensor** before allowing a vote
- ✅ Enforces **one vote per authentication** via a software vote-lock mechanism
- ✅ Stores votes securely on an **SD card** with timestamps for a permanent audit trail
- ✅ Provides multi-modal feedback via a **16×2 LCD**, **LEDs**, and a **buzzer**
- ✅ Counts results in **seconds** instead of hours

## 👥 Team

- Arpan Adhikari
- Purnima Bhattrai
- Sandesh Khadka
- Sanjog Sharma

---

## 🏗️ System Architecture

The system consists of five integrated units, orchestrated by a central ESP32:

| Unit | Component | Role |
|------|-----------|------|
| 🔐 Authentication | R307 Fingerprint Sensor | Verifies voter identity against stored templates |
| 🗳️ Voting | 5 Push Buttons | Candidate selection interface |
| 🖥️ Display | 16×2 LCD (I2C) + LEDs | Real-time status and voting feedback |
| 💾 Storage | SD Card Module | Non-volatile vote logging with timestamps |
| 🧠 Control | ESP32 (WROOM-32) | Central processing and voting logic |

<p align="center">
  <img src="photos/Circuit_Diagram.jpg" alt="Circuit Diagram">
</p>

### Voting Workflow

```
Power ON → System Initializes (LCD, Fingerprint, SD Card)
        → LCD: "System Ready"
        → Voter places finger on sensor
        → Fingerprint matched against stored templates
             ├─ ❌ Invalid → LCD: "Invalid Fingerprint, Try Again"
             └─ ✅ Valid   → LCD: "Verified, Cast Your Vote"
                          → Voting unlocked (exactly 1 vote)
                          → Voter presses 1 of 5 candidate buttons
                          → Vote recorded to SD card with timestamp
                          → Green LED + single beep confirmation
                          → Voting locked again → next voter
```

### Key Security Features

- **Duplicate-vote prevention** — the system stays in a *locked* state and only unlocks for exactly one voting action after a successful fingerprint match. Re-authentication is required for every vote.
- **Immutable audit trail** — every vote is logged to the SD card in structured CSV/TXT format with candidate and timestamp.
- **Feedback for all outcomes** — green LED/single beep for success; red LED/multiple beeps for errors, aiding accessibility.

---

## 🔩 Hardware Components

- **ESP32 Dev Board (WROOM-32)** — central microcontroller with WiFi/Bluetooth
- **R307 Fingerprint Sensor** — biometric authentication with on-board template storage
- **5× Push Buttons** — candidate selection
- **16×2 LCD Display (I2C)** — user feedback and status
- **SD Card Module** — non-volatile vote storage
- **Green & Red LEDs** — visual status indicators
- **Buzzer** — audible feedback
- Resistors, jumper wires, capacitors, 5V power supply

## 🧰 Software & Tools

- **Arduino IDE** with Embedded C/C++
- ESP32 Board Library, R307 Fingerprint Library, SD Card Library, LCD I2C Library
- **Backend bridge**: Python (FastAPI + Socket.IO + PySerial)
- **Frontend dashboard**: HTML, CSS, Vanilla JS

---

## 🖥️ EVM Command Center Dashboard

A real-time web dashboard for managing the EVM:

- **Real-time Logs** — see everything happening on the ESP32 in a terminal-style interface
- **Voter Verification** — send Voter IDs directly to the ESP32 from the web
- **Auto-reconnect** — automatically finds and connects to your ESP32 serial port
- **Premium UI** — dark mode, glassmorphism, and responsive design

<p align="center">
  <img src="photos/command_center.jpg" width="700" alt="EVM Command Center Dashboard">
</p>

## 📁 Project Structure

```
Biometric_EVM/
├── ESP32_Code/        # Embedded firmware (Arduino/C++)
├── backend/           # Python bridge (FastAPI + Socket.IO + PySerial)
├── frontend/          # Web dashboard (HTML, CSS, Vanilla JS)
├── voters.db          # Registered voter data
└── README.md
```

## 🚀 Getting Started

### 1. Flash the ESP32

1. Open the sketch in `ESP32_Code/` with **Arduino IDE**
2. Install the required libraries (ESP32 board support, R307 fingerprint, SD, LCD I2C)
3. Select your ESP32 board and port, then upload

### 2. Run the Backend

Ensure you have Python installed.

```bash
cd backend
pip install -r requirements.txt
python main.py
```

### 3. Open the Dashboard

Open `frontend/index.html` in any modern browser.

> **Notes**
> - The backend defaults to `115200` baud to match the ESP32 firmware.
> - It auto-detects the ESP32 serial port (CP210x, CH340, or generic USB Serial).

---

## 📊 Sample Results Log

After an election cycle, the SD card contains data like:

| Candidate | Votes Received |
|-----------|----------------|
| Candidate 1 | 12 |
| Candidate 2 | 9 |
| Candidate 3 | 5 |
| Candidate 4 | 7 |
| Candidate 5 | 10 |

## 🔮 Future Enhancements

- **VVPAT Integration** — thermal printer for a voter-verified paper audit trail
- **Multi-modal Biometrics** — facial recognition alongside fingerprints to prevent spoofing
- **Data Encryption** — AES encryption for SD card storage
- **Remote Monitoring Dashboard** — secure web dashboard for election officials
- **Wireless Reporting** — GSM/WiFi transmission of results to central authorities
- **Tamper Detection** — hardware security to detect unauthorized access
- **Vote Confirmation Step** — let voters review their selection before final submission