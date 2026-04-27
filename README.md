# 🏠 Domus

> An embedded home automation system running on Arduino Mega 2560 — control RGB lighting, motorized shutters, heating, ventilation and security from a centralized OLED + keypad hub.

[![PlatformIO](https://img.shields.io/badge/PlatformIO-5.x-orange?logo=platformio)](https://platformio.org)
[![Tests](https://img.shields.io/badge/Tests-96%20passed-brightgreen?logo=unity)](#testing)
[![License](https://img.shields.io/badge/License-MIT-blue)](#license)
[![Platform](https://img.shields.io/badge/Platform-Arduino%20Mega%202560-00979D?logo=arduino)](https://www.arduino.cc)

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Hardware](#hardware)
- [Installation](#installation)
- [Simulation](#simulation)
- [Menu Navigation](#menu-navigation)
- [Testing](#testing)
- [Project Structure](#project-structure)
- [License](#license)

---

## Overview

Domus is an embedded home automation system written in C++ with PlatformIO with a clean object-oriented architecture, native unit tests, and Wokwi simulation support.

The system can be controlled in two ways:

- **Centralized hub** — 128×64 OLED display + 4×4 keypad with a room-oriented 3-level menu
- **Manual wall control** — dedicated push buttons per device (light toggle, shutter open/close)

---

## Features

| Subsystem | Components | Capabilities |
|---|---|---|
| **Living Room** | RGB LED + Shutter (28BYJ-48) | ON/OFF, dimming, RGB color, shutter open/close |
| **Bedroom** | RGB LED + Shutter (28BYJ-48) | ON/OFF, dimming, RGB color, shutter open/close |
| **Climate** | DHT11 + Relay + L293D | Auto heating (hysteresis), auto VMC (>60% humidity), time-slot schedule, manual overrides |
| **Security** | Buzzer + Servo SG90 | 3 melodies (doorbell / custom / alarm), PIN-protected electronic door |
| **HMI** | OLED SSD1306 + 4×4 Keypad | 3-level menu, 30s screensaver, PIN entry, date/time setting, schedule management |
| **Time** | RTC DS1307 | Real-time clock, auto-set to compile time if uninitialized |
| **Persistence** | EEPROM 4KB | PIN, target temperature, schedule slots — survives reboot |

---

## Architecture

```
src/
├── drivers/        Light · Shutter · Button         (hardware abstraction)
├── core/           Room · Schedule · PinEntry        (pure C++, natively testable)
│                   FieldEditor · EEPROMManager
├── managers/       ClimateManager · SecurityManager  (business logic + orchestration)
│                   TimeManager · DoorManager
└── ui/             MenuEngine · UIManager             (OLED + keypad, 8-state FSM)
```

**Golden rule: no `delay()` in `loop()`.**
All components use non-blocking state machines driven by `millis()` / `micros()`.

Full diagrams (block diagram, class diagram, sequence, FSM, pin mapping, loop flowchart) are available in [`docs/diagrams/`](docs/diagrams/).

---

## Hardware

| Component | Qty | Role |
|---|---|---|
| Arduino Mega 2560 | 1 | Main microcontroller |
| OLED SSD1306 128×64 (I2C) | 1 | Hub display |
| 4×4 Matrix Keypad | 1 | Hub input |
| RTC DS1307 (I2C) | 1 | Real-time clock |
| Common cathode RGB LED | 2 | Living room + bedroom lighting |
| 28BYJ-48 stepper + ULN2003 | 2 | Living room + bedroom shutters |
| DHT11 | 1 | Temperature + humidity sensor |
| 5V relay module | 1 | Heater control |
| DC motor + L293D | 1 | VMC ventilation |
| SG90 servo | 1 | Electronic door lock |
| Passive buzzer | 1 | Doorbell + alarm |
| Push buttons | 7 | Wall manual control |

> **Simulation**: all components are available in Wokwi and Proteus 8.

---

## Installation

### Prerequisites

- [VS Code](https://code.visualstudio.com/) + [PlatformIO IDE](https://platformio.org/install/ide?install=vscode) extension
- [Wokwi Simulator](https://marketplace.visualstudio.com/items?itemName=wokwi.wokwi-vscode) extension (free account required)

### Clone and build

```bash
git clone https://github.com/your-username/domus.git
cd domus

# Build for Arduino Mega
pio run -e mega

# Run all native unit tests (no hardware required)
pio test -e native
```

### Default PIN

The default PIN is `1234`. It is written to EEPROM on first boot and persists across reboots. To change it, use the **Settings** menu on the OLED after entering the current PIN.

---

## Simulation

### Wokwi (recommended)

1. Build the firmware: `pio run -e mega`
2. Start simulation: `Ctrl+Shift+P` → **Wokwi: Start Simulator**
3. The circuit is defined in [`diagram.json`](diagram.json)

### Proteus 8

1. Build the release firmware: `pio run -e mega_release`
   The `.hex` is automatically copied to `proteus/domus.hex` by the post-build script.
2. Open `proteus/domus.pdsprj` in Proteus 8
3. Start the simulation

---

## Menu Navigation

Access the menu from the **screensaver** by pressing `*`.

```
*  →  Main menu
       ├── 1. Living Room
       │     ├── Light         (#  toggle ON/OFF)
       │     ├── RGB Color     (1:R+ 2:G+ 3:B+ 4:Warm 5:White 6:Toggle)
       │     ├── Open shutter  (#)
       │     └── Close shutter (#)
       ├── 2. Bedroom          (same as Living Room)
       ├── 3. Climate
       │     ├── A/B : target temp ±0.5°C
       │     ├── 1   : Heater AUTO ↔ FORCED
       │     └── 2   : VMC AUTO ↔ FORCED
       └── 4. Settings         (PIN required)
             ├── 1. Set date/time
             └── 2. Schedule slots
```

| Key | Global role |
|---|---|
| `A` | Cursor up |
| `B` | Cursor down |
| `#` | Confirm / Backspace in field editor |
| `*` | Back / Open menu from screensaver / Cancel |
| `1`–`9` | Direct shortcut to item N |

The display returns to screensaver automatically after **30 seconds** of inactivity.

---

## Testing

96 native unit tests — no hardware or simulator required.

```bash
pio test -e native
```

```
======================== SUMMARY ========================
Environment    Test              Status    Duration
-------------  ----------------  --------  ------------
native         test_light        PASSED    00:00:18.565
native         test_climate      PASSED    00:00:04.021
native         test_menu         PASSED    00:00:07.485
native         test_shutter      PASSED    00:00:05.579
native         test_room         PASSED    00:00:02.134
native         test_timemanager  PASSED    00:00:02.725
native         test_security     PASSED    00:00:02.253
native         test_door         PASSED    00:00:02.434
native         test_fieldeditor  PASSED    00:00:02.518
native         test_eeprom       PASSED    00:00:02.515
===== 132 test cases: 132 succeeded in 00:00:50.230 =====
```

Tests use lightweight mocks (`mock_arduino.h`, `mock_dht.h`, `mock_rtclib.h`, `mock_tone.h`, `mock_eeprom.h`, `mock_servo.h`) located in `test/mocks/`. No Arduino toolchain is needed to run the tests.

---

## Project Structure

```
domus/
├── include/
│   └── Config.h                  # Centralized pin mapping + system constants
├── src/
│   ├── main.cpp                  # setup() + loop() + doorbell ISR
│   ├── core/
│   │   ├── Room/                 # Aggregates Light + Shutter + Buttons
│   │   ├── Schedule/             # Time-slot heating schedule with day filter
│   │   ├── PinEntry/             # PIN input and validation
│   │   ├── FieldEditor/          # Generic numeric field sequence editor
│   │   └── EEPROMManager/        # Persistent storage: PIN, temp, schedule
│   ├── drivers/
│   │   ├── Light/                # Simple and RGB LED, PWM dimming
│   │   ├── Shutter/              # Non-blocking stepper motor (micros-based)
│   │   └── Button/               # Software debounce, rising-edge detection
│   ├── managers/
│   │   ├── ClimateManager/       # DHT11, hysteresis, VMC, Schedule
│   │   ├── SecurityManager/      # 3 non-blocking melodies (state machine)
│   │   ├── TimeManager/          # DS1307 RTC, compile-time fallback
│   │   └── DoorManager/          # Servo door, 5s auto-close timer
│   └── ui/
│       ├── MenuEngine/           # Generic engine: cursor, scroll, callbacks
│       └── UIManager/            # 8-state FSM, PIN gate, 3-level navigation
├── test/
│   ├── mocks/                    # Arduino stubs for native tests
│   ├── test_light/
│   ├── test_shutter/
│   ├── test_room/
│   ├── test_climate/
│   ├── test_menu/
│   ├── test_timemanager/
│   ├── test_security/
│   ├── test_door/
│   ├── test_fieldeditor/
│   └── test_eeprom/
├── docs/
│   ├── diagrams/                 # draw.io files (block, classes, sequence, FSM, pins, loop)
│   ├── technical.md
│   ├── user_guide.md
│   └── deployment.md
├── proteus/
│   └── domus.pdsprj
├── diagram.json                  # Wokwi circuit
├── wokwi.toml
└── platformio.ini
```

---
