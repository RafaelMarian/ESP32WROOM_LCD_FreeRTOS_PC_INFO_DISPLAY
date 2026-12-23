\# ESP32-AirScope



Dual-core \*\*FreeRTOS\*\* wireless telemetry monitor built on \*\*ESP32-WROOM-32\*\* and a \*\*128x64 monochrome graphic LCD\*\* (\*\*Crystal Clear Technology G64128S23YBW00\*\*, ST7565/NT7534-compatible 8-bit 6800 parallel interface), paired with a host-side Python sender (`airscope\_sender.py`) that streams live laptop CPU and RAM metrics over \*\*UDP\*\* with \*\*CRC-16/CCITT\*\* validation.



\---



\## Key Features



\* \*\*Dual-Core FreeRTOS Task Pinning:\*\*

&#x20; \* \*\*Core 0 (`NetRxTask`):\*\* Listens on `UDP 5005`, verifies the `0xA5 0x5A` Start-of-Frame marker and \*\*CRC-16/CCITT\*\*, detects sequence gaps (`LOSS`), counts checksum errors (`CRCerr`), and pushes samples into a FreeRTOS queue.

&#x20; \* \*\*Core 1 (`DisplayTask`):\*\* Renders at \~20 FPS via `U8g2` with a top status bar (`RSSI`, `RX`, `LOSS`), live CPU/RAM readouts, a 116-sample scrolling CPU graph, IP/CRC status, and an inverted alert banner when `CPU >= 85.0%`.

\* \*\*Compact 10-Byte Binary Telemetry Frame:\*\* Little-endian framing over UDP with integrity checking.

\* \*\*Host-Isolated 2.4 GHz Workflow:\*\* Uses a Windows Mobile Hotspot on \*\*2.4 GHz\*\* so the ESP32-WROOM-32 connects directly to the laptop while the laptop can keep its 5 GHz upstream connection.



\---



\## Hardware Setup



| LCD Pin | Signal | ESP32-WROOM-32 / External | Notes |

| :--- | :--- | :--- | :--- |

| `1` | `VSS` | `GND` | Common ground |

| `2` | `VDD` | `3.3V` or `VIN` (`5V`) | Match module rating; `R/W` is tied to `GND` |

| `3` | `V0` | `10 kΩ` pot wiper | Contrast between `VDD` and `GND` (or negative bias if required by panel) |

| `4` | `RES` | `GPIO 19` | Hardware reset |

| `5` | `CS` | `GPIO 5` | Chip select |

| `6` | `RS` | `GPIO 16` | Data / Command |

| `7` | `R/W` | `GND` | Write-only mode |

| `8` | `E` | `GPIO 17` | Enable strobe |

| `9` | `D0` | `GPIO 13` | Data bit 0 |

| `10` | `D1` | `GPIO 14` | Data bit 1 |

| `11` | `D2` | `GPIO 27` | Data bit 2 |

| `12` | `D3` | `GPIO 26` | Data bit 3 |

| `13` | `D4` | `GPIO 25` | Data bit 4 |

| `14` | `D5` | `GPIO 33` | Data bit 5 |

| `15` | `D6` | `GPIO 32` | Data bit 6 |

| `16` | `D7` | `GPIO 23` | Data bit 7 |

| `17` | `A` | `3.3V` / `5V` via `100–220 Ω` | Backlight anode (use resistor to protect LED) |

| `18` | `K` | `GND` | Backlight cathode |



\---



\## Wire Protocol (UDP Port `5005`, 10 Bytes, Little-Endian)



| Offset | Field | Type | Description |

| :--- | :--- | :--- | :--- |

| `0..1` | `SOF` | `uint8\_t\[2]` | `0xA5, 0x5A` |

| `2..3` | `seq` | `uint16\_t` | Wrapping sequence counter |

| `4..5` | `cpu\_x10` | `uint16\_t` | CPU usage \* 10 (e.g., `425` = `42.5%`) |

| `6..7` | `ram\_x10` | `uint16\_t` | RAM usage \* 10 (e.g., `610` = `61.0%`) |

| `8..9` | `crc16` | `uint16\_t` | CRC-16/CCITT (`poly 0x1021`, `init 0xFFFF`) over bytes `2..7` |



\---



\## Project Structure



```text

ESP32-AirScope/

├── firmware/

│   └── esp32\_airscope.ino   # Arduino sketch (WiFi STA, FreeRTOS tasks, U8g2 6800)

├── host/

│   └── airscope\_sender.py   # Python UDP telemetry sender using psutil

└── README.md

```



\---



\## Getting Started



\### 1. Enable a 2.4 GHz Hotspot on the Laptop

1\. Open \*\*Settings -> Network \& internet -> Mobile hotspot\*\*.

2\. Set the band to \*\*2.4 GHz\*\* (ESP32-WROOM-32 does not support 5 GHz Wi-Fi), configure SSID/password, and turn it on.



\### 2. Flash the ESP32 Firmware

1\. Open `firmware/esp32\_airscope.ino` in \*\*Arduino IDE\*\* with the ESP32 board package and \*\*U8g2\*\* library installed.

2\. Update `WIFI\_SSID` and `WIFI\_PASS` to match your hotspot.

3\. Flash to \*\*ESP32-WROOM-32\*\* and note the IP address displayed on the LCD.



\### 3. Run the Host Sender

```bash

pip install psutil

```



Update `ESP32\_IP` inside `host/airscope\_sender.py` to match the LCD IP, then run:



```bash

python host/airscope\_sender.py

```



\---



\## License



MIT License.



# ESP32WROOM_LCD_FreeRTOS_PC_INFO_DISPLAY
