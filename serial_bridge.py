import re
import time
import serial
import requests

# Change COM6 to match your ESP32 port in Arduino IDE
COM_PORT = "COM6"
BAUD_RATE = 115200
API_URL = "http://127.0.0.1:5000/api/telemetry"

PATTERN = re.compile(r"\((\d+)%\)\s*\|\s*Radar:(\d)")

def main():
    print(f"Listening to ESP32 on {COM_PORT} at {BAUD_RATE} baud...")
    ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=1)
    time.sleep(2)

    while True:
        try:
            line = ser.readline().decode("utf-8", errors="ignore").strip()
            match = PATTERN.search(line)
            if match:
                rain_pct = int(match.group(1))
                radar = match.group(2) == "1"
                payload = {
                    "node_id": "NODE-RH-01",
                    "rain_percent": rain_pct,
                    "radar_detected": radar,
                }
                requests.post(API_URL, json=payload, timeout=1)
                print(f"Synced -> Rain: {rain_pct}% | Radar: {radar}")
        except Exception as e:
            print(f"Bridge warning: {e}")
            time.sleep(1)

if __name__ == "__main__":
    main()