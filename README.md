# Fall Detection System — ESP32 Accelerometer Sensing & GPS Emergency Alerting

ESP32-based wearable **fall detection and GPS-enabled emergency alert system** combining an **ADXL345** tri-axial digital accelerometer (`±16g`, I2C), a **TinyGPS++** NMEA UART GPS receiver (`9600` baud), multi-phase impact/inactivity/posture signal processing, a live Leaflet/OpenStreetMap web telemetry dashboard, and automated **Twilio REST API** SMS alerting.

---

## System Architecture

```mermaid
flowchart TD
    ADXL["ADXL345 3-Axis Accelerometer<br/>(I2C, ±16g Range)"] --> SENSE["Acquire ax, ay, az<br/>Compute |a|, Roll/Pitch/Yaw &<br/>5-Sample Sliding Variance"]
    GPS["NMEA UART GPS Receiver<br/>(SoftwareSerial GPIO 16/17 @ 9600)<br/>TinyGPS++ Parser"] -->|gps.encode| LOC["Live Coordinates & Speed<br/>(lat, lng, km/h)"]
    SENSE --> P1["Phase 1: Impact<br/>accelMag > 5.5"]
    P1 --> P2["Phase 2: Inactivity (300–1000 ms)<br/>5-Sample totalVar < 0.1"]
    P2 --> P3["Phase 3: Lying Posture (> 1000 ms)<br/>||az| - 9.8| < 2.5, |ax|,|ay| < 2.5"]
    P3 -- "Confirmed & Cooldown > 30 s" --> SMS["Twilio HTTPS POST<br/>Impact |a| + GPS Coordinates"]
    LOC --> SMS
    SENSE --> HTTP["ESP32 HTTP Server (:80)<br/>/readADXL345 · /readGPS · /resetFall"]
    LOC --> HTTP
```

---

## Sensing, Signal Processing & GPS Workflow

### 1. Accelerometer & Multi-Phase Fall Detection (`firmware/DT.ino`)
- **Sensor Interface**: Interfaces an **ADXL345** (`Adafruit_ADXL345_Unified`) over I2C (`Wire.begin()`) configured to `ADXL345_RANGE_16_G`, computing total acceleration magnitude $|a| = \sqrt{a_x^2 + a_y^2 + a_z^2}$ and `atan2`-based Euler roll, pitch, and yaw angles.
- **3-Phase Detection (`advancedFallDetection`)**:
  1. **Impact**: Flags `highAccelDetected` when `accelMag > 5.5` while maintaining a 5-sample sliding buffer of `(ax, ay, az)` accelerations.
  2. **Post-Impact Inactivity**: Between `300 ms` and `1000 ms` post-impact, computes per-axis sample variance (`calculateVariance`) summed into `totalVar = xVar + yVar + zVar` and checks `totalVar < 0.1` to confirm post-fall stillness.
  3. **Posture Confirmation**: After `1000 ms`, verifies resting gravity alignment (`abs(abs(az) - 9.8) < 2.5 && abs(ax) < 2.5 && abs(ay) < 2.5`), latches `fallDetected` with a `30,000 ms` (`FALL_COOLDOWN`) refractory timer, and triggers emergency alerting.
- **Manual Reset**: Supports a debounced hardware pushbutton on `GPIO 5` (`INPUT_PULLUP`, `50 ms` debounce in `checkResetButton()`) and `GET /resetFall` over HTTP.

### 2. GPS Acquisition & Emergency Alert Integration (`firmware/DT.ino`, `firmware/html.h`)
- **Hardware Interface**: Reads NMEA serial sentences from an external UART GPS module over `SoftwareSerial gpsSerial(16, 17)` (`RX = GPIO 16`, `TX = GPIO 17`) at `9600` baud and feeds each incoming byte to `TinyGPSPlus gps` (`gps.encode()`) inside `loop()`.
- **SMS Emergency Payload (`getLocationString`, `sendTwilioSMS`)**: When a fall is confirmed, `getLocationString()` checks `gps.location.isValid()` and formats `"Lat: <lat>, Lon: <lng>"` (6 decimal places)—or `"Location not available"` if no fix is active—and embeds it with impact magnitude into an HTTPS `POST` to Twilio's `Messages.json` endpoint (`base64` Basic Auth). A `sendFallAlert()` helper also formats clickable Google Maps query links (`https://www.google.com/maps/search/?api=1&query=<lat>,<lng>`).
- **Live Web Dashboard (`firmware/html.h`)**: Serves a two-tab **ESP32 Sensor Dashboard** on port `80` polling `/readADXL345` (orientation + fall status) and `/readGPS` (`[latitude, longitude, speed_kmph]`) with Leaflet/OpenStreetMap marker tracking and JSON export.

*(An alternate variant in `variants/cancel_window/` preserves `finaldt.ino` + `html1.h`, which adds a `5 s` manual cancel grace window on `GPIO 12` using static fallback coordinates.)*

---

## Hardware Pinout (`ESP32`)

| Component | Interface | ESP32 GPIO | Configuration |
|---|---|---|---|
| ADXL345 Accelerometer | I2C (`Wire`) | Default I2C (`GPIO 21` SDA / `GPIO 22` SCL) | `±16g` full-scale range |
| NMEA GPS Module | UART (`SoftwareSerial`) | `GPIO 16` (RX) / `GPIO 17` (TX) | `9600` baud (`TinyGPS++`) |
| Reset Pushbutton | Digital Input | `GPIO 5` | `INPUT_PULLUP` (`50 ms` debounce) |

---

## Repository Structure

```text
Fall-Detection-System/
├── firmware/
│   ├── DT.ino        # GPS-enabled 3-phase fall detection firmware (TinyGPS++ + ADXL345 + Twilio)
│   └── html.h        # Two-tab web dashboard (Accelerometer + GPS & Leaflet map)
└── variants/
    └── cancel_window/
        ├── finaldt.ino # 5-second cancel-window variant (GPIO 12) with static coordinates
        └── html1.h     # Single-page dashboard with Reset Fall button
```

---

## Configuration & Setup

1. Install ESP32 board support and libraries (`Adafruit ADXL345`, `Adafruit Unified Sensor`, `TinyGPS++`, `EspSoftwareSerial`).
2. In `firmware/DT.ino`, populate your local credentials before flashing (do not commit real credentials):
   - `ssid`, `password` (Wi-Fi STA)
   - `twilio_sid`, `twilio_auth`, `from_number`, `to_number`
3. Flash to the ESP32 and open Serial Monitor at `9600` baud to view Wi-Fi IP, GPS fix status, and fall-detection logs.
