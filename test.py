import socket
import struct
import time
import threading

# Configuration: Mapping Ports to Struct Formats and Dummy Data
STRUCT_CONFIG = {
    10012: {
        "name": "IMU",
        "fmt": "<BI" + "BI" * 12,
        "data": [1, int(time.time()), *([10, 100] * 12)]
    },
    10013: {
        "name": "Navigation",
        "fmt": "<BI" + "BI" * 13,
        "data": [2, int(time.time()), *([20, 200] * 13)]
    },
    10014: {
        "name": "Control",
        "fmt": "<BI B H B H B H", 
        "data": [
            3,          # ph
            1776600260, # timestamp (reconstructed from your bytes)
            1,          # pid1
            45,         # pitch_data (uint16)
            2,          # pid2
            90,         # yaw_data (uint16)
            3,          # pid3
            1           # rcs_cmd (uint16)
        ]
    }
    # Add other ports/structs here...
}

def tcp_sender_thread(port, config, ip='127.0.0.1'):
    name = config["name"]
    fmt = config["fmt"]
    values = config["data"]
    
    # Pre-pack the binary data
    packet = struct.pack(fmt, *values)

    while True:
        try:
            print(f"[{name}] Attempting to connect to {ip}:{port}...")
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
                s.connect((ip, port))
                print(f"[{name}] Connected! Sending data...")
                
                while True:
                    s.sendall(packet)
                    time.sleep(0.1) # 10Hz
                    
        except (ConnectionRefusedError, BrokenPipeError, ConnectionResetError):
            print(f"[{name}] Connection lost/refused on port {port}. Retrying in 2s...")
            time.sleep(2)
        except Exception as e:
            print(f"[{name}] Unexpected error: {e}")
            break

def main():
    threads = []
    for port, config in STRUCT_CONFIG.items():
        # Each struct gets its own dedicated TCP connection thread
        t = threading.Thread(target=tcp_sender_thread, args=(port, config), daemon=True)
        threads.append(t)
        t.start()

    print("All TCP Senders active. Waiting for receivers...")
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("\nStopping...")

if __name__ == "__main__":
    main()