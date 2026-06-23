# 🐍 ESP-NOW Snake Game — Wireless Joystick + LED Matrix

A wireless Snake game built with two ESP32 microcontrollers communicating via **ESP-NOW** (no Wi-Fi router needed). A joystick controls the snake on an 8×8 LED dot matrix display in real time.

---

## 📸 Project Overview

| Component | Role |
|---|---|
| ESP32 #1 + HW-504 Joystick | Transmitter — reads joystick and sends direction wirelessly |
| ESP32 #2 + HW-109 LED Matrix | Receiver — runs the snake game and displays it |
| ESP-NOW Protocol | Peer-to-peer 2.4GHz wireless, no router required |

---

## 🎮 How to Play

- **Tilt joystick** → move the snake (Up / Down / Left / Right)
- **Eat the food** (blinking dot) → snake grows longer
- **Hit a wall or yourself** → game over animation plays, game auto-restarts
- **Press SW button** on joystick → restart the game anytime
- **Score** is shown in binary on the top row after game over

---

## 🧰 Hardware Required

| Component | Quantity |
|---|---|
| ESP32 Dev Module | 2 |
| HW-504 Joystick Module | 1 |
| HW-109 MAX7219 8×8 LED Matrix | 1 |
| Jumper wires | Several |
| USB cables (for power/flashing) | 2 |

---

## 🔌 Wiring

### ESP32 #1 — Transmitter (Joystick)

| HW-504 Pin | ESP32 #1 Pin |
|---|---|
| VCC | 3.3V |
| GND | GND |
| VRX | GPIO34 |
| VRY | GPIO35 |
| SW | GPIO25 |

### ESP32 #2 — Receiver (LED Matrix)

| HW-109 Pin | ESP32 #2 Pin |
|---|---|
| VCC | **5V** |
| GND | GND |
| DIN | GPIO23 (MOSI) |
| CS | GPIO5 |
| CLK | GPIO18 (SCK) |

> ⚠️ The HW-109 requires **5V** power. Do not connect VCC to 3.3V or the display will be dim or not work.

---

## 📁 Project Structure

```
esp-now-snake-game/
├── transmitter/
│   └── transmitter.ino       # ESP32 #1 — Joystick sender
├── receiver/
│   └── receiver.ino          # ESP32 #2 — Snake game + matrix
└── README.md
```

---

## ⚙️ Setup & Installation

### 1. Install Arduino IDE
Download from [arduino.cc](https://www.arduino.cc/en/software)

### 2. Add ESP32 board support
In Arduino IDE → File → Preferences → Additional Board Manager URLs, add:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```
Then go to Tools → Board → Board Manager → search **esp32** → Install

### 3. Install required library
Arduino IDE → Tools → Manage Libraries → search:
```
MD_MAX72XX
```
Install **MD_MAX72XX by MajicDesigns** (install all dependencies when prompted)

### 4. Find your ESP32 #2 MAC address
Flash this sketch on ESP32 #2 and note the MAC printed in Serial Monitor:
```cpp
#include <WiFi.h>
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  Serial.println(WiFi.macAddress());
}
void loop() {}
```

### 5. Update MAC address in transmitter code
Open `transmitter/transmitter.ino` and replace the MAC:
```cpp
uint8_t receiverMAC[] = {0xF4, 0x2D, 0xC9, 0x73, 0xE6, 0x7C};  // ← your ESP32 #2 MAC
```

### 6. Flash both ESP32s
| Order | Board | Sketch |
|---|---|---|
| First | ESP32 #2 | `receiver.ino` |
| Second | ESP32 #1 | `transmitter.ino` |

> ⚠️ Always flash and power the **receiver first**, then the transmitter.

---

## 🎛️ Game Settings

Open `receiver/receiver.ino` and adjust these defines at the top:

```cpp
#define GAME_SPEED  300   // ms per step — lower = faster snake
                          // 300 = easy | 200 = medium | 100 = hard

#define MAX_LENGTH  64    // maximum snake length (8x8 = 64 cells)

#define GRID_SIZE   8     // grid size (matches 8x8 matrix)
```

---

## 🔧 Troubleshooting

| Problem | Fix |
|---|---|
| `Send: FAIL` in Serial Monitor | Make sure receiver is powered and running first |
| Matrix shows nothing | Check VCC is connected to **5V**, not 3.3V |
| Matrix shows wrong pattern | Change `FC16_HW` to `GENERIC_HW` in receiver code |
| Snake moves in wrong direction | Swap VRX and VRY wires on the joystick |
| Dot drifts without touching joystick | Adjust threshold values (`< 1000` / `> 3000`) in transmitter |
| ESP-NOW not connecting | Ensure both ESP32s use `esp_wifi_set_channel(1, ...)` |

---

## 📡 How ESP-NOW Works Here

```
Joystick tilt
     ↓
ESP32 #1 reads ADC → converts to dx/dy packet
     ↓
ESP-NOW send (2.4GHz, peer-to-peer, no router)
     ↓
ESP32 #2 receives packet in callback
     ↓
Snake direction updated → matrix redrawn
```

- Range: up to ~200m open air
- Latency: < 5ms
- No Wi-Fi router or internet needed

---

## 📊 MAC Addresses (example — yours will differ)

| Board | MAC Address |
|---|---|
| ESP32 #1 (Transmitter) | `28:05:A5:32:C5:48` |
| ESP32 #2 (Receiver) | `F4:2D:C9:73:E6:7C` |

---

## 🧠 Key Technical Notes

- **ESP32 Arduino core v3.x** changed the ESP-NOW send callback signature from `const uint8_t*` to `const wifi_tx_info_t*` — this project uses the new signature
- **SPI and ESP-NOW conflict** — `MD_MAX72XX` (SPI) must not be called inside the ESP-NOW receive callback. A `volatile bool updated` flag is used so `loop()` handles display updates safely
- Both ESP32s are locked to **Wi-Fi channel 1** using `esp_wifi_set_channel()` to ensure reliable communication

---

## 📜 License

MIT License — free to use, modify, and share.

---

## 🙌 Author

Built with ❤️ using ESP-NOW, Arduino, and a lot of Serial Monitor debugging.