# Predictive Maintenance System – Industrial Motor Health Monitoring

## 📌 About the Project

**Predictive Maintenance System** is an IoT-based industrial motor monitoring solution that continuously tracks critical parameters to detect potential failures before they occur. The system uses real-time vibration analysis, temperature monitoring, and current sensing to provide early warnings of motor degradation.

The system monitors:

- **Vibration levels** – using MPU6050 accelerometer with FFT analysis for bearing fault detection
- **Motor temperature** – using DS18B20 digital temperature sensor
- **Current consumption** – using ACS712 current sensor
- **Dominant frequency** – vibration frequency spectrum analysis for identifying mechanical faults

If any parameter exceeds predefined thresholds, the system triggers:

- **Local alerts** – LED blinking and buzzer on the ESP32 module
- **Remote alerts** – Real-time warnings on a web dashboard
- **Visual indicators** – OLED display showing current readings and status

All data is transmitted via Wi-Fi using HTTP POST requests to a Node.js backend, which serves a live monitoring dashboard with interactive gauges and FFT spectrum visualization.

---

# 🧠 How It Works

The ESP32 microcontroller reads data from multiple sensors simultaneously.

| Sensor | Function | Communication |
|---------|-----------|---------------|
| MPU6050 | 3-axis accelerometer for vibration measurement | I²C |
| DS18B20 | Digital temperature sensor | OneWire |
| ACS712 | Hall-effect current sensor (AC/DC) | Analog |
| OLED Display | Real-time status and readings | I²C |
| LED + Buzzer | Local alert indicators | Digital I/O |

The system performs:

- Real-time vibration magnitude calculation using the Euclidean norm of X, Y, and Z accelerations.
- 128-point Fast Fourier Transform (FFT) for frequency spectrum analysis.
- Threshold-based alerting using configurable parameters.
- Data logging by sending JSON to the web server every 2 seconds.

The web dashboard provides:

- Analog-style gauges
- FFT frequency spectrum chart
- Vibration trend chart
- Real-time alert management
- ESP32 connection monitoring

---

# 🛠️ Hardware Used

| Component | Model / Specification |
|------------|----------------------|
| Microcontroller | ESP32 Dev Module |
| Vibration Sensor | MPU6050 (3-axis accelerometer + gyroscope) |
| Temperature Sensor | DS18B20 (Digital Waterproof Sensor) |
| Current Sensor | ACS712 (5A variant) |
| Display | 0.96" OLED SSD1306 (I²C) |
| Alerts | Active Buzzer + Red LED |
| Power Supply | USB or 5V Adapter |

---

# 💻 Tech Stack

| Layer | Technology |
|--------|------------|
| Firmware (ESP32) | C++ (Arduino Framework) |
| FFT Library | ArduinoFFT |
| Backend | Node.js + Express.js |
| Frontend | HTML5, CSS3, JavaScript |
| Communication | HTTP (ESP32HTTPClient) |

---

# 📁 Repository Structure

```text
MOTORMAINTENANCE/
│
├── PredictiveMaintenance/
│   └── PredictiveMaintenance.ino    # Main ESP32 firmware
│
├── pms-dashboard/
│   ├── node_modules/                # Installed dependencies (generated after npm install)
│   ├── server.js                    # Express backend server
│   ├── dashboard.html               # Main monitoring dashboard
│   ├── login.html                   # Login page
│   ├── styles.css                   # Dashboard styling
│   ├── script.js                    # Frontend logic
│   ├── package.json                 # Project metadata and dependencies
│   └── package-lock.json
│
└── README.md
```

---

# 🔧 Key Features

## ESP32 Firmware Capabilities

- Multi-sensor integration (MPU6050, DS18B20, ACS712)
- Real-time FFT analysis
- Wi-Fi connectivity with automatic reconnection
- OLED display for live monitoring
- Configurable threshold-based alerts
- LED and buzzer notifications

## Web Dashboard Features

- Secure login authentication
- Analog gauges for sensor values
- FFT spectrum visualization
- Historical vibration trend graph
- Real-time alerts
- ESP32 connection status
- Automatic data refresh every 2 seconds

---

# 🚀 How to Run This Project

## ⚠️ Important Note

The `node_modules` folder is not included in this repository. Install the dependencies locally before running the application.

---

# 1. Prerequisites

Install the following software:

- Node.js v14 or later
- Arduino IDE
- ESP32 Board Package for Arduino IDE
- USB Driver for ESP32

---

# 2. Hardware Connections

| ESP32 Pin | Component |
|------------|------------|
| GPIO 21 | OLED SDA, MPU6050 SDA |
| GPIO 22 | OLED SCL, MPU6050 SCL |
| GPIO 4 | DS18B20 Data |
| GPIO 34 | ACS712 Analog Output |
| GPIO 5 | Buzzer |
| GPIO 19 | LED |

---

# 3. Setup the Web Dashboard

```bash
cd web_dashboard
npm install
node server.js
```

The server will start at:

```text
http://YOUR_SERVER_IP:3000
```

---

# 4. Upload ESP32 Firmware

Open:

```text
esp32_firmware/PredictiveMaintenance.ino
```

in Arduino IDE.

Install the following libraries:

- Adafruit GFX
- Adafruit SSD1306
- ArduinoFFT
- ArduinoJson
- DallasTemperature
- OneWire
- Adafruit MPU6050

Configure Wi-Fi credentials:

```cpp
const char* ssid = "Your_WiFi_SSID";
const char* password = "Your_WiFi_Password";
const char* serverUrl = "http://YOUR_SERVER_IP:3000/api/data";
```

Board Selection:

```text
Tools → Board → ESP32 Arduino → ESP32 Dev Module
```

Select the appropriate COM Port and click **Upload**.

---

# 5. Access the Dashboard

Open your browser:

```text
http://YOUR_SERVER_IP:3000
```

Default Login Credentials:

```text
Username : admin
Password : admin123
```

---

# 📊 System Performance

## Monitoring Parameters

| Parameter | Range | Threshold | Sensor |
|------------|--------|------------|---------|
| Vibration | 0 – 2 g | 1.0 g | MPU6050 |
| Temperature | -55°C to +125°C | 60°C | DS18B20 |
| Current | 0 – 5 A | 0.01 A | ACS712 |
| Frequency | 0 – 100 Hz | 50 Hz | MPU6050 FFT |

---


# 📝 Configuration

## Threshold Adjustment

Modify these values inside the firmware:

```cpp
#define VIBRATION_THRESHOLD      1.0
#define TEMP_THRESHOLD           60.0
#define CURRENT_THRESHOLD        0.01
#define FREQ_THRESHOLD_BEARING   50.0
```

---
