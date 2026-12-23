import socket
import struct
import time
import psutil

ESP32_IP = "192.168.137.105"  # <-- Pune aici IP-ul afișat pe LCD-ul ESP32!
UDP_PORT = 5005

def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc

def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    seq = 0
    print(f"Trimit telemetrie live catre {ESP32_IP}:{UDP_PORT} (Ctrl+C pentru oprire)...")

    while True:
        cpu_pct = psutil.cpu_percent(interval=0.1)  # eșantionare la 100 ms
        ram_pct = psutil.virtual_memory().percent

        cpu_x10 = int(round(cpu_pct * 10))
        ram_x10 = int(round(ram_pct * 10))

        payload = struct.pack("<HHH", seq, cpu_x10, ram_x10)
        crc = crc16_ccitt(payload)
        frame = b"\xA5\x5A" + payload + struct.pack("<H", crc)

        sock.sendto(frame, (ESP32_IP, UDP_PORT))
        seq = (seq + 1) & 0xFFFF

if __name__ == "__main__":
    main()
