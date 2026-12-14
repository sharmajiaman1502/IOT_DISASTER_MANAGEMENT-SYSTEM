# IoT Disaster Management System

An **ESP32 DevKit (USB-C)** powered autonomous safety and multi-hazard detection rover capable of real-time monitoring for **floods, earthquakes, landslides, fires, and toxic gas leaks**, featuring dual wireless telemetry (**Blynk IoT Cloud** over 2.4 GHz Wi-Fi and **Classic Bluetooth** offline backup) with automated obstacle/hazard braking.

---

## Team & Institution

* **Institution:** Maulana Azad National Institute of Technology (MANIT), Bhopal, India
* **Faculty Guide:** Dr. Vijay Bhaskar Semwal
* **Group Members:**
  * **Aryan Gupta** (26212011123)
  * **Harsh Gupta** (26212011112)
  * **Aman Sharma** (26212011121)

---

## Key Features

* **Multi-Hazard Real-Time Detection:**
  * **Flood / Rising Water Level:** HC-SR04 ultrasonic ranging triggers an alert and auto-stops the rover when water/obstacles come within `< 12 cm`.
  * **Earthquake / Ground Tremor:** MPU6050 6-axis IMU calculates net acceleration deviation (`|a_total - 9.8| > 3.0 m/s²`) while parked (`!isMoving`) to avoid false triggers during locomotion.
  * **Landslide / Soil Saturation:** Capacitive/resistive soil moisture probe maps raw 12-bit ADC readings to `0–100%` and alerts when saturation exceeds `80%`.
  * **Fire & Toxic Gas Leak:** MQ-2 gas sensor (`> 2000` on 12-bit ADC) paired with DHT11 ambient temperature monitoring (`> 45.0 °C`).
* **Autonomous Emergency Response:** Immediately halts all 4WD motors (`moveRover(0)`), activates the local **Red Alert LED** and **Active Piezo Buzzer**, and pushes live alerts to the operator's smartphone.
* **Dual Wireless Control & Telemetry:**
  * **Primary Mode (Wi-Fi + Blynk IoT):** Live sensor gauges (`V0`–`V3`), text status banner (`V4`), and D-pad `Push` steering controls (`V5`).
  * **Offline Backup Mode (Classic Bluetooth):** Connects via `Disaster_Rover_BT` using single-character commands (`F`, `B`, `L`, `R`, `S`) without requiring internet access.
* **Brownout-Free Power Isolation:** Separates the `7.4V` (2x 18650 Li-ion) motor supply from the `5V`/`3.3V` logic and sensor rails with a unified common ground (`GND`).

---

## Hardware Components

| Component | Specification / Model | Role |
| :--- | :--- | :--- |
| **Microcontroller** | ESP32 DevKit (30-Pin, USB-C, CP2102) | Main dual-core processor, Wi-Fi & Bluetooth hub |
| **Motor Driver** | L298N Dual H-Bridge Module | Drives 4x TT DC gear motors (skid-steering) |
| **Flood Sensor** | HC-SR04 Ultrasonic Distance Sensor | Measures water surface / obstacle distance (`2–400 cm`) |
| **Earthquake Sensor** | MPU6050 6-Axis Accelerometer & Gyroscope | Detects seismic vibrations and ground tilt via I2C |
| **Landslide Sensor** | Soil Moisture Sensor Module + Fork Probe | Measures soil water saturation (`0–100%`) |
| **Smoke & Gas Sensor** | MQ-2 Combustible Gas & Smoke Sensor | Detects LPG, smoke, and flammable gases |
| **Fire / Temp Sensor** | DHT11 Digital Temperature & Humidity Sensor | Monitors ambient heat spikes (`°C`) |
| **Local Alarms** | Active Piezo Buzzer + 5mm Red LED (`220Ω` resistor) | Instant audio-visual hazard warning on rover |
| **Power Supplies** | 2x 18650 Li-ion Pack (`7.4V`) + 5V USB / 4x AA Pack | Isolated motor power vs. logic/sensor power |

---

## Conflict-Free ESP32 Pin Mapping

### Left Side Pins (Top to Bottom)
| ESP32 Pin | Connected Component | Pin / Function |
| :--- | :--- | :--- |
| **`3V3`** | Left Red (`+`) Rail | `3.3V` power for DHT11, MPU6050, Soil Sensor |
| **`GND`** | Left Blue (`-`) Rail | Common Ground (bridged to Right Blue `-` rail) |
| **`D4`** | DHT11 Sensor | `DATA` (`OUT` / `S`) |
| **`D5`** | HC-SR04 Sensor | `Trig` |
| **`D18`** | HC-SR04 Sensor | `Echo` |
| **`D21`** | MPU6050 IMU | `SDA` (I2C Data) |
| **`D22`** | MPU6050 IMU | `SCL` (I2C Clock) |

### Right Side Pins (Top to Bottom)
| ESP32 Pin | Connected Component | Pin / Function |
| :--- | :--- | :--- |
| **`VN`** | Right Red (`+`) Rail | `5V` power for HC-SR04 and MQ-2 Gas Sensor |
| **`GND`** | Right Blue (`-`) Rail | Common Ground (shared with L298N `GND`) |
| **`D13`** | L298N Motor Driver | `IN2` (Left Motors) |
| **`D12`** | L298N Motor Driver | `IN1` (Left Motors — *unplug during code upload*) |
| **`D14`** | L298N Motor Driver | `IN3` (Right Motors) |
| **`D27`** | Red Alert LED | Anode (`+`) via `220Ω` current-limiting resistor |
| **`D26`** | Active Buzzer | Positive (`+`) leg |
| **`D25`** | L298N Motor Driver | `IN4` (Right Motors) |
| **`D35`** | MQ-2 Gas Sensor | `A0` (Analog Output) |
| **`D34`** | Soil Moisture Sensor | `A0` (Analog Output) |

> **Note:** Keep both black jumper caps installed on `ENA` and `ENB` on the L298N board, and leave the L298N `5V` screw terminal disconnected when powering the ESP32 via USB-C or a separate battery pack.

---

## Software & Arduino IDE Setup

1. **Install ESP32 Board Support:**
   * Open **Arduino IDE** -> **File > Preferences** -> Add `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json` to *Additional Boards Manager URLs*.
   * Go to **Tools > Board > Boards Manager**, search `esp32`, and install **esp32 by Espressif Systems**.
2. **Install Required Libraries** (**Sketch > Include Library > Manage Libraries**):
   * `Blynk` by Volodymyr Shymanskyy
   * `Adafruit MPU6050` by Adafruit *(click **Install All** for dependencies)*
   * `DHT sensor library` by Adafruit
3. **Configure Board & Partition Scheme:**
   * **Board:** `ESP32 Dev Module` (or `DOIT ESP32 DEVKIT V1`)
   * **Partition Scheme:** **`Huge APP (3MB No OTA/1MB SPIFFS)`** *(required to fit Wi-Fi + Blynk + Classic Bluetooth together)*
   * **Baud Rate:** `115200`
4. **Upload Firmware:**
   * Enter your `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`, and 2.4 GHz Hotspot `ssid` / `pass` at the top of the `.ino` sketch.
   * Temporarily unplug `D12`, click **Upload** (hold `BOOT` for 2 seconds if prompted), and reconnect `D12` once complete.

---

## Blynk IoT & Bluetooth Control Setup

### 1. Blynk Datastreams & Widgets
| Virtual Pin | Name | Data Type | Range / Units | Dashboard Widget |
| :---: | :--- | :---: | :---: | :--- |
| **`V0`** | Temperature | `Double` | `0 – 100 °C` | Gauge |
| **`V1`** | Water Distance | `Integer` | `0 – 200 cm` | Gauge |
| **`V2`** | Soil Moisture | `Integer` | `0 – 100 %` | Gauge |
| **`V3`** | Smoke Level | `Integer` | `0 – 4095` | Gauge |
| **`V4`** | Alert Status | `String` | — | Value Display / Label |
| **`V5`** | Rover Drive | `Integer` | `0 – 4` | 4x Styled Buttons (`Push` mode: `1`=Fwd, `2`=Back, `3`=Left, `4`=Right, `0`=Stop) |

### 2. Offline Bluetooth Backup (`Disaster_Rover_BT`)
1. Pair your Android phone with **`Disaster_Rover_BT`** in Bluetooth settings.
2. Open **Serial Bluetooth Terminal** and connect to `Disaster_Rover_BT`.
3. Send single-character commands: **`F`** (Forward), **`B`** (Backward), **`L`** (Left), **`R`** (Right), **`S`** (Stop).

---

## Safety & Troubleshooting Notes

* **2.4 GHz Wi-Fi Only:** The ESP32 does not detect 5 GHz hotspots; ensure your mobile hotspot **AP Band** is set to `2.4 GHz`.
* **Never Dual-Feed `5V`:** Never connect the L298N `5V` output or external AA battery pack to `VN` while the USB-C cable is plugged into a PC.
* **GPIO 12 Strapping Pin:** If flashing stalls at `Connecting...`, disconnect `D12` (`IN1`) during upload and reconnect afterward.
