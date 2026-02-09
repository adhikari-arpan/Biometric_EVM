import serial
import serial.tools.list_ports
import threading
import time
import socketio
import asyncio
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
import uvicorn
from sqlalchemy import create_engine, Column, String, Integer
from sqlalchemy.ext.declarative import declarative_base
from sqlalchemy.orm import sessionmaker

# --- DATABASE SETUP ---
DATABASE_URL = "sqlite:///./voters.db"
Base = declarative_base()

class Voter(Base):
    __tablename__ = "voters"
    voter_id = Column(String, primary_key=True, index=True)
    name = Column(String)
    address = Column(String)
    citizenship_no = Column(String)
    parents_name = Column(String)

engine = create_engine(DATABASE_URL, connect_args={"check_same_thread": False})
SessionLocal = sessionmaker(autocommit=False, autoflush=False, bind=engine)
Base.metadata.create_all(bind=engine)

# Seed initial data if empty
def seed_db():
    db = SessionLocal()
    if db.query(Voter).count() == 0:
        voters = [
            Voter(voter_id="V123", name="John Doe", address="Kathmandu, Nepal", citizenship_no="12-34-5678", parents_name="Robert / Mary Doe"),
            Voter(voter_id="V456", name="Jane Smith", address="Pokhara, Nepal", citizenship_no="98-76-5432", parents_name="Michael / Sarah Smith"),
            Voter(voter_id="V789", name="Aarav Sharma", address="Lalitpur, Nepal", citizenship_no="45-67-1234", parents_name="Rajesh / Sunita Sharma"),
        ]
        db.add_all(voters)
        db.commit()
    db.close()

seed_db()

# --- ESP32 CONFIGURATION ---
BAUD_RATE = 115200
ser = None

# --- FASTAPI & SOCKET.IO ---
app = FastAPI()
sio = socketio.AsyncServer(async_mode='asgi', cors_allowed_origins='*')
socket_app = socketio.ASGIApp(sio, app)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

def find_esp32_port():
    ports = serial.tools.list_ports.comports()
    for port in ports:
        # Check for various common UART/ESP32 descriptions
        if any(desc in port.description for desc in ["CP210", "CH340", "USB", "UART", "Silicon Labs"]):
            return port.device
    return None

def serial_reader():
    global ser
    loop = asyncio.new_event_loop()
    asyncio.set_event_loop(loop)
    
    last_print_time = 0
    
    while True:
        if ser and ser.is_open:
            try:
                if ser.in_waiting > 0:
                    line = ser.readline().decode('utf-8', errors='ignore').strip()
                    if line:
                        print(f"Serial: {line}")
                        loop.run_until_complete(sio.emit('serial_data', {'data': line}))
            except Exception as e:
                print(f"❌ Error reading serial: {e}")
                ser = None
        else:
            port = find_esp32_port()
            if port:
                try:
                    # Print attempt every 5 seconds to avoid spamming
                    if time.time() - last_print_time > 5:
                        print(f"🔄 Attempting to connect to ESP32 on {port}...")
                        last_print_time = time.time()
                        
                    ser = serial.Serial(port, BAUD_RATE, timeout=1)
                    print(f"✅ Successfully connected to {port}")
                    loop.run_until_complete(sio.emit('status', {'connected': True}))
                except serial.SerialException as e:
                    if time.time() - last_print_time > 5:
                        print(f"⚠️ Found {port} but could not open it. Is another program (like Arduino IDE) using it? Error: {e}")
                        last_print_time = time.time()
                except Exception as e:
                    if time.time() - last_print_time > 5:
                        print(f"❌ Unexpected error connecting to {port}: {e}")
                        last_print_time = time.time()
            else:
                if time.time() - last_print_time > 10:
                    print("[Search] No ESP32 detected. Please plugin your ESP32.")
                    last_print_time = time.time()
        time.sleep(0.1)

threading.Thread(target=serial_reader, daemon=True).start()

@sio.event
async def connect(sid, environ):
    print(f"Client connected: {sid}")
    await sio.emit('status', {'connected': ser is not None and ser.is_open})

@sio.event
async def search_voter(sid, data):
    voter_id = data.get('voter_id')
    db = SessionLocal()
    voter = db.query(Voter).filter(Voter.voter_id == voter_id).first()
    db.close()
    
    if voter:
        return {
            "status": "success",
            "voter": {
                "voter_id": voter.voter_id,
                "name": voter.name,
                "address": voter.address,
                "citizenship_no": voter.citizenship_no,
                "parents_name": voter.parents_name
            }
        }
    return {"status": "error", "message": "Voter not found"}

@sio.event
async def send_voter_id(sid, data):
    voter_id = data.get('voter_id')
    if ser and ser.is_open and voter_id:
        print(f"Sending Voter ID to ESP32: {voter_id}")
        ser.write((voter_id + '\n').encode())
        return {"status": "success"}
    return {"status": "error", "message": "Serial port not connected"}

if __name__ == "__main__":
    uvicorn.run(socket_app, host="0.0.0.0", port=8000)
