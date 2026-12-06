# ESP32 Smart Light Controller (DS1307 RTC, LDR & Blynk IoT)

![ESP32 DevKitC V4](https://img.shields.io/badge/ESP32-DevKitC_V4-111827?style=flat-square&logo=espressif&logoColor=white)
![Arduino C++](https://img.shields.io/badge/Firmware-Arduino_C%2B%2B-00979D?style=flat-square&logo=arduino&logoColor=white)
![Blynk IoT](https://img.shields.io/badge/IoT-Blynk_Cloud-2BB673?style=flat-square)
![Wokwi](https://img.shields.io/badge/Simulation-Wokwi-7C3AED?style=flat-square)
![DS1307 + LCD 16x2](https://img.shields.io/badge/I2C-DS1307_%2B_LCD_0x27-0F766E?style=flat-square)
[![License: MIT](https://img.shields.io/badge/License-MIT-1E293B?style=flat-square)](LICENSE)

ESP32 DevKitC V4 lighting controller in Arduino C++ combining `DS1307` real-time clock scheduling (`18:30–05:30`), `LDR` ambient brightness sensing (`GPIO 34` ADC mapped to `0–150` estimated lux, threshold `<= 20`), `16x2` I2C LCD telemetry, relay load switching, and bidirectional `Blynk` Cloud synchronization (`1000 ms` timer interval).

---

## 1. System Architecture & Mode State Machine

### Hardware & Cloud Topology

```mermaid
flowchart LR
    subgraph Inputs["Sensors"]
        LDR["LDR Photoresistor (GPIO 34)"]
        RTC["DS1307 RTC (I2C 21/22)"]
    end

    MCU["ESP32 DevKitC V4 (Arduino C++)"]

    subgraph Outputs["Local Display & Load"]
        LCD["LCD 16x2 I2C (0x27)"]
        LED["Red LED + 330 Ohm (GPIO 2)"]
        RLY["Relay Module (GPIO 16)"]
    end

    BLYNK["Blynk Cloud (V0-V4)"]

    LDR -- "Analog ADC 0-4095" --> MCU
    RTC -- "I2C SDA/SCL" --> MCU
    MCU -- "I2C SDA/SCL" --> LCD
    MCU -- "Digital 3.3V" --> LED
    MCU -- "Digital 3.3V" --> RLY
    MCU -- "V0/V2/V3/V4 (1000 ms)" --> BLYNK
    BLYNK -- "V1/V3 Control" --> MCU

    classDef inNode fill:#ecfdf5,stroke:#059669,color:#064e3b,stroke-width:1.5px;
    classDef mcuNode fill:#eff6ff,stroke:#2563eb,color:#1e3a8a,stroke-width:1.5px;
    classDef outNode fill:#fef3c7,stroke:#d97706,color:#78350f,stroke-width:1.5px;
    class LDR,RTC inNode;
    class MCU,BLYNK mcuNode;
    class LCD,LED,RLY outNode;
```

### Automatic vs. Manual Override Control Logic

Writing a manual command on Blynk virtual pin `V3` automatically disarms `AutoMode` and pushes `V1 = 0` back to the dashboard so remote manual overrides are never overwritten by the `1000 ms` periodic timer.

```mermaid
stateDiagram-v2
    [*] --> AutoMode : Boot default (cheDoTuDong = true)
    AutoMode --> AutoLightOn : Night 18h30-05h30 OR lux <= 20
    AutoMode --> AutoLightOff : Daytime AND lux > 20
    AutoLightOn --> AutoLightOff : Daytime AND lux > 20
    AutoLightOff --> AutoLightOn : Night 18h30-05h30 OR lux <= 20
    AutoLightOn --> ManualMode : Blynk V3 write (auto sets V1 = 0)
    AutoLightOff --> ManualMode : Blynk V3 write (auto sets V1 = 0)
    ManualMode --> AutoMode : Blynk V1 = 1 (re-evaluate RTC/LDR)
```

---

## 2. Operational Parameters & Blynk Contract

| Parameter | Configured Value | Source (`Code.ino`) |
| :--- | ---: | :--- |
| Night auto-ON window | `18:30 – 05:30` | `capNhatTrangThaiDen()` |
| Ambient light threshold | `<= 20` estimated lux | `ldrThreshold = 20` (`map(adc, 0, 4095, 0, 150)`) |
| Telemetry & control period | `1000 ms` | `BlynkTimer` (`guiDuLieuSensor`, `capNhatTrangThaiDen`) |
| LCD I2C address & size | `0x27` (`16 × 2`) | `LiquidCrystal_I2C lcd(0x27, 16, 2)` |
| Serial debug baud rate | `115200 bps` | `Serial.begin(115200)` |

### Blynk Virtual Pins

| Virtual Pin | Direction | Payload | Function |
| :---: | :---: | :---: | :--- |
| `V0` | `ESP32 -> Blynk` | `0–23` | Current RTC hour |
| `V1` | `Blynk <-> ESP32` | `0 / 1` | Auto mode toggle (firmware resets to `0` on manual `V3` write) |
| `V2` | `ESP32 -> Blynk` | `0–59` | Current RTC minute |
| `V3` | `Blynk <-> ESP32` | `0 / 1` | Manual LED/Relay switch & live output status telemetry |
| `V4` | `ESP32 -> Blynk` | `0–150` | Linear-mapped estimated ambient lux |

### Wokwi Simulation Circuit

![Wokwi ESP32 smart light simulation](docs/images/wokwi-simulation.jpg)

---

## 3. Hardware Pinout & Electrical Limits

| Peripheral / Signal | ESP32 Pin | Interface | Voltage (V) | Pull Resistor / Circuit Safety Notes |
| :--- | :---: | :---: | ---: | :--- |
| LDR analog output (`AO`) | `GPIO 34` (`ADC1_CH6`) | Analog In | `0.0 – 3.3 V` | Input-only GPIO (no internal pull-up/down); powered from `3V3` |
| Status red LED (`led1`) | `GPIO 2` | Digital Out | `3.3 V` | Wired in series with `330 Ω` current-limiting resistor (`r1`) to `GND` |
| Relay module input (`IN`) | `GPIO 16` | Digital Out | `3.3 V` | Logic signal `HIGH` energizes relay; coil `VCC` supplied from `5V` |
| I2C Data (`LCD` & `DS1307`) | `GPIO 21` | I2C `SDA` | `3.3 V` MCU | Shared bus (`LCD 0x27` + `DS1307`); see voltage warning below |
| I2C Clock (`LCD` & `DS1307`) | `GPIO 22` | I2C `SCL` | `3.3 V` MCU | Shared bus; external pull-ups tied to bus reference rail |
| `LCD` / `DS1307` / `Relay` power | `5V` / `GND` | Power | `5.0 V` | Common ground across all peripherals required on physical boards |

> [!CAUTION]
> **Two hardware hazards in the unmodified Wokwi `diagram.json` before assembling a physical board:**
> 1. **RTC ground mis-wiring (`diagram.json` line 38):** `rtc1:GND` is wired to `esp:23` (`GPIO 23`) instead of `GND`. On real hardware, connect `DS1307 GND` directly to an ESP32 `GND` pin.
> 2. **5V I2C bus on 3.3V ESP32 GPIOs:** Both `DS1307` and `LCD 16x2` run from `5V` (`esp:5V`) with `SDA`/`SCL` tied directly to `GPIO 21/22` (`3.6 V` absolute maximum). Insert a bidirectional `3.3V <-> 5V` I2C level shifter (or replace `DS1307` with a `3.3V` `DS3231`) before powering physical hardware.

---

## 4. Repository Layout

```text
.
├── Code.ino                       # ESP32 firmware (RTC, LDR, LCD, Relay, Blynk)
├── diagram.json                   # Original Wokwi circuit export
├── libraries.txt                  # Wokwi library dependencies
├── wokwi-project.txt              # Original Wokwi simulation project URL
├── docs/images/
│   └── wokwi-simulation.jpg       # Wokwi circuit capture
├── .gitignore                     # Excludes local credentials (secrets.h) and editor files
└── LICENSE                        # MIT License
```

---

## 5. Quickstart (Wokwi & Arduino IDE)

### 1. Open Simulation or Clone Locally

- **Wokwi simulation:** `https://wokwi.com/projects/411048675433188353`
- **Local clone:**

```bash
git clone https://github.com/lesongthao/esp32-smart-light-blynk.git
cd esp32-smart-light-blynk
```

### 2. Configure Blynk Credentials & Wi-Fi

Create a Blynk template with datastreams `V0–V4` and replace the credentials at the top of `Code.ino` (never commit real auth tokens; keep local secrets in an ignored `secrets.h`):

```cpp
#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

const char* ssid = "Wokwi-GUEST";
const char* password = "";
```

### 3. Install Required Libraries & Verify

Install the three libraries listed in `libraries.txt`: `LiquidCrystal I2C`, `RTClib`, and `BlynkESP32_BT_WF`. Start the simulation or flash the ESP32 and confirm `115200 bps` Serial output logs every `1 s`:

```text
19 Giờ 05 Phút  Độ Sáng: 14 LED: Bật
```

---

## 6. Known Firmware Constraints & Troubleshooting

- **Unthrottled LCD refresh in `loop()`:** `Code.ino` reads `rtc.now()` and updates the I2C LCD on every `loop()` iteration without a timer guard, and prints `giaTriLux` without trailing spaces (leaving stale digits if lux drops from 3 digits to 1–2 digits). Moving LCD updates into the `1000 ms` `BlynkTimer` callback with `snprintf` padding removes bus saturation and digit artifacts.
- **Approximate lux scale:** `map(giaTriLDR, 0, 4095, 0, 150)` is a linear simulation approximation rather than a calibrated logarithmic LDR transfer curve; calibrate against a reference lux meter or swap to a digital `BH1750` sensor for field use.
- **No RTC detected (`Khong tim thay RTC`):** Verify `DS1307` power and I2C wiring (`GPIO 21`/`GPIO 22`), and ensure `GND` is connected to `GND` rather than `GPIO 23` on physical boards.

---

## 7. License

This project is released under the [MIT License](LICENSE).
