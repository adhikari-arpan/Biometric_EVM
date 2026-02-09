# EVM Command Center Dashboard

A premium, real-time dashboard for managing the Electronic Voting Machine (ESP32).

## Features
- **Real-time Logs**: See everything happening on the ESP32 in a beautiful terminal interface.
- **Voter Verification**: Send Voter IDs directly to the ESP32 from the web.
- **Auto-reconnect**: Automatically finds and connects to your ESP32 serial port.
- **Premium UI**: Dark mode, glassmorphism, and responsive design.

## Project Structure
- `backend/`: Python bridge (FastAPI + Socket.IO + PySerial).
- `frontend/`: Web dashboard (HTML, CSS, Vanilla JS).

## How to Run

### 1. Backend
Ensure you have Python installed.
```bash
cd backend
pip install -r requirements.txt
python main.py
```

### 2. Frontend
Open `frontend/index.html` in any modern browser.

## Notes
- The backend defaults to `115200` baud rate to match your ESP32 code.
- It attempts to auto-detect the ESP32 port (CP210x, CH340, or generic USB Serial).
