<a href="#readme"><img src="https://capsule-render.vercel.app/api?type=waving&color=0:0EA5E9,100:FACC15&height=220&section=header&text=ESP32%20SMART%20LIGHT&fontSize=44&fontColor=ffffff&animation=fadeIn" alt="ESP32 Smart Light banner" /></a>

# ESP32 Smart Light Control with Blynk, RTC and LDR

> IoT lighting controller that combines time scheduling, light sensing, relay control, LCD display, and Blynk remote monitoring.

<a href="#readme"><img src="https://img.shields.io/badge/ESP32-DevKit-111827?style=flat-square&logo=espressif&logoColor=white" alt="ESP32" /></a>
<a href="#readme"><img src="https://img.shields.io/badge/Arduino-C%2B%2B-00979D?style=flat-square&logo=arduino&logoColor=white" alt="Arduino" /></a>
<a href="#readme"><img src="https://img.shields.io/badge/Blynk-IoT-2BB673?style=flat-square" alt="Blynk" /></a>
<a href="#readme"><img src="https://img.shields.io/badge/Wokwi-Simulation-7C3AED?style=flat-square" alt="Wokwi" /></a>
<a href="#readme"><img src="https://img.shields.io/badge/RTC-DS1307-F97316?style=flat-square" alt="DS1307 RTC" /></a>
<a href="#readme"><img src="https://img.shields.io/badge/LCD-I2C_16x2-0F766E?style=flat-square" alt="LCD I2C" /></a>

## <a name="table-of-contents"></a>Table of Contents

- [Overview](#overview)
- [Visual Preview](#visual-preview)
- [Project Highlights](#project-highlights)
- [Features](#features)
- [Tech Stack](#tech-stack)
- [System Architecture](#architecture)
- [Hardware Connections](#hardware-connections)
- [Control Logic](#control-logic)
- [Blynk Virtual Pins](#blynk-virtual-pins)
- [Quick Start](#quick-start)
- [Project Structure](#project-structure)
- [Troubleshooting](#troubleshooting)
- [Author](#author)

## <a name="overview"></a>Overview

This project implements a smart lighting controller using an ESP32 DevKit, an LDR light sensor, a DS1307 real-time clock, a relay module, an LED indicator, an I2C LCD 16x2, and Blynk IoT.

The controller supports both automatic and manual operation. In automatic mode, the light is switched on during a configured night time window or when ambient light is low. In manual mode, the user can control the light from the Blynk dashboard, and the system disables auto mode to respect the manual command.

The project was originally built as a Wokwi simulation and can be used as a portfolio project for Embedded / IoT fresher applications.

## <a name="visual-preview"></a>Visual Preview

### Wokwi Simulation Circuit

![Wokwi ESP32 smart light simulation](docs/images/wokwi-simulation.jpg)

## <a name="project-highlights"></a>Project Highlights

- Built ESP32 firmware in Arduino C/C++ for a smart light control system.
- Integrated DS1307 RTC to make time-based lighting decisions.
- Read analog LDR values on GPIO34 and mapped them to an estimated lux range.
- Controlled an LED and relay output from ESP32 GPIO pins.
- Displayed real-time clock, light level, and LED state on a 16x2 I2C LCD.
- Connected the system to Blynk for remote monitoring and manual control.
- Implemented auto/manual mode switching with Blynk virtual pins.

## <a name="features"></a>Features

- Automatic light control by time:
  - ON from `18:30` to `05:30`.
- Automatic light control by ambient brightness:
  - ON when estimated lux is `<= 20`.
  - OFF when estimated lux is `> 20`.
- Manual control from Blynk.
- Auto mode toggle from Blynk.
- LCD display:
  - Current time.
  - LDR/lux value.
  - LED state.
- Serial Monitor logging for debugging.
- Relay output for real lighting load simulation.

## <a name="tech-stack"></a>Tech Stack

<a href="#tech-stack"><img src="https://skillicons.dev/icons?i=arduino,cpp,git,github,vscode" alt="Tech stack icons" /></a>

| Area | Technologies |
|---|---|
| Microcontroller | ESP32 DevKit C V4 |
| Firmware | Arduino C/C++ |
| IoT Platform | Blynk |
| Simulation | Wokwi |
| Sensors | LDR/photoresistor, DS1307 RTC |
| Display | I2C LCD 16x2 |
| Actuator | Relay module, LED |
| Communication | Wi-Fi, I2C, Blynk virtual pins |

## <a name="architecture"></a>System Architecture

```mermaid
flowchart TD
    A[LDR sensor] -->|Analog GPIO34| B[ESP32]
    C[DS1307 RTC] -->|I2C SDA/SCL| B
    B -->|I2C| D[LCD 16x2]
    B -->|GPIO2| E[LED indicator]
    B -->|GPIO16| F[Relay module]
    B -->|Wi-Fi| G[Blynk Cloud]
    G --> H[Blynk mobile/web dashboard]
    H -->|V1 auto mode| B
    H -->|V3 manual LED control| B
    B -->|V0 hour, V2 minute, V4 lux, V3 state| G
```

## <a name="hardware-connections"></a>Hardware Connections

| Component | ESP32 Pin | Purpose |
|---|---|---|
| LDR AO | GPIO34 | Analog light reading |
| LED | GPIO2 | Light state indicator |
| Relay IN | GPIO16 | Relay/light output control |
| LCD SDA | GPIO21 | I2C data |
| LCD SCL | GPIO22 | I2C clock |
| RTC SDA | GPIO21 | I2C data |
| RTC SCL | GPIO22 | I2C clock |
| LCD VCC / RTC VCC / Relay VCC | 5V | Power |
| LDR VCC | 3V3 | Sensor power |
| GND pins | GND | Common ground |

> Note: In the current Wokwi wiring, RTC `GND` is connected to `GPIO23`. For real hardware, connect RTC `GND` to an ESP32 `GND` pin.

## <a name="control-logic"></a>Control Logic

```mermaid
flowchart TD
    A[Read RTC time and LDR value] --> B{Auto mode enabled?}
    B -->|No| C[Use Blynk manual LED state]
    B -->|Yes| D{Time from 18:30 to 05:30?}
    D -->|Yes| E[Turn light ON]
    D -->|No| F{Lux <= 20?}
    F -->|Yes| E
    F -->|No| G[Turn light OFF]
    E --> H[Update LED and relay]
    G --> H
    C --> H
    H --> I[Update LCD, Serial Monitor and Blynk]
```

**Google XYZ summary:** Built an ESP32 smart light controller, measured by **1-second periodic sensor/Blynk updates**, by combining **RTC-based scheduling, LDR brightness sensing, relay control, LCD feedback, and Blynk remote control**.

## <a name="blynk-virtual-pins"></a>Blynk Virtual Pins

| Virtual Pin | Direction | Function |
|---|---|---|
| `V0` | ESP32 -> Blynk | Current hour |
| `V1` | Blynk -> ESP32 | Auto mode toggle |
| `V2` | ESP32 -> Blynk | Current minute |
| `V3` | Both | LED state display and manual LED control |
| `V4` | ESP32 -> Blynk | Estimated light level in lux |

## <a name="quick-start"></a>Quick Start

### 1. Open in Wokwi

This project was exported from Wokwi:

```text
https://wokwi.com/projects/411048675433188353
```

Files required by Wokwi:

```text
Code.ino
diagram.json
libraries.txt
```

### 2. Configure Blynk

Create a Blynk template and replace the placeholders in `Code.ino`:

```cpp
#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"
```

For Wokwi simulation, Wi-Fi can use:

```cpp
const char* ssid = "Wokwi-GUEST";
const char* password = "";
```

### 3. Install required libraries

Wokwi uses `libraries.txt`:

```text
LiquidCrystal I2C
RTClib
BlynkESP32_BT_WF
```

### 4. Run simulation

Start the Wokwi simulation and observe:

- LCD time and LDR/LED display.
- Serial Monitor logs.
- Blynk dashboard values and controls.
- LED and relay state changes.

## <a name="project-structure"></a>Project Structure

```text
.
├── Code.ino           # ESP32 firmware
├── diagram.json       # Wokwi wiring diagram
├── libraries.txt      # Wokwi library list
├── wokwi-project.txt  # Original Wokwi project note
├── README.md          # GitHub project documentation
└── .gitignore         # Local/private file exclusions
```

## <a name="troubleshooting"></a>Troubleshooting

| Problem | Suggested fix |
|---|---|
| Blynk does not connect | Check template ID, template name, auth token, and Wi-Fi settings |
| LCD does not show text | Check I2C wiring: SDA GPIO21, SCL GPIO22, address `0x27` |
| RTC not found | Check RTC power and I2C wiring; on real hardware connect GND to GND |
| LED/relay always off | Check auto mode, current RTC time, and lux threshold |
| Manual control ignored | Turn off auto mode or use V3 manual switch, which automatically disables auto mode |
| Lux value seems approximate | The code maps ADC `0-4095` to `0-150 lux` as a simple simulation estimate |

## <a name="author"></a>Author

**Le Song Thao**<br>
Engineering degree - Electronics and Telecommunications Engineering<br>
Major: Industrial Electronics and Informatics

## <a name="license"></a>License

This project was created for learning, IoT simulation, and portfolio demonstration.

<a href="#readme"><img src="https://capsule-render.vercel.app/api?type=waving&color=0:FACC15,100:0EA5E9&height=110&section=footer" alt="Footer banner" /></a>
