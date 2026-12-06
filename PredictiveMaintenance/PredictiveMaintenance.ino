/**
 * Complete Predictive Maintenance System for ESP32
 * Components: MPU6050, DS18B20, ACS712, OLED, Buzzer, Red LED
 * Sends data via HTTP to Node.js web server
 * 
 * Pin Connections:
 * - MPU6050 SDA: GPIO21
 * - MPU6050 SCL: GPIO22
 * - OLED SDA: GPIO21
 * - OLED SCL: GPIO22
 * - DS18B20: GPIO4
 * - ACS712: GPIO34 (ADC)
 * - Buzzer: GPIO18
 * - Red LED: GPIO19
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <arduinoFFT.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ============= WiFi CREDENTIALS =============
const char* ssid = "WIFI_USERNAME";
const char* password = "PASSWORD";
const char* serverUrl = "http://10.39.224.195:3000/api/data";  // Node.js server endpoint

// ============= PIN DEFINITIONS =============
// I2C Pins for MPU6050 and OLED
#define I2C_SDA 21
#define I2C_SCL 22

// Sensor Pins
#define DS18B20_PIN 4     // GPIO4 - DS18B20 data pin
#define ACS712_PIN 34      // GPIO34 - ACS712 analog input (ADC1)

// Output Pins
#define BUZZER_PIN 18      // GPIO18 - Buzzer control
#define LED_PIN 19         // GPIO19 - Red LED indicator

// ============= I2C ADDRESSES =============
#define MPU6050_ADDR 0x68
#define OLED_ADDR 0x3C

// ============= OLED SETTINGS =============
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ============= DS18B20 SETTINGS =============
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);

// ============= ACS712 SETTINGS =============
#define ACS712_SENSITIVITY 0.185  // 185 mV/A for 5A module
#define ACS712_VREF 3.3           // ESP32 ADC reference voltage
#define ADC_RESOLUTION 4095        // 12-bit ADC
#define AC_FREQUENCY 50            // 50Hz AC
#define ZERO_POINT 512             // Zero current ADC value (adjust based on calibration)

// ============= FFT SETTINGS =============
#define SAMPLES 128                // Number of samples for FFT
#define SAMPLING_FREQ 200           // Sampling frequency in Hz

float vReal[SAMPLES];
float vImag[SAMPLES];
unsigned int samplingPeriod;
unsigned long microSeconds;

// Create FFT object
ArduinoFFT<float> FFT = ArduinoFFT<float>();

// ============= GLOBAL VARIABLES =============
// MPU6050 data
float ax = 0, ay = 0, az = 0;
float vibration_magnitude = 0;
float mpu_temp = 0;
float dominant_freq = 0;
float peak_magnitude = 0;

// DS18B20 data
float motor_temperature = 0;
bool ds18b20_status = false;

// ACS712 data
float current_rms = 0;
float power = 0;
bool acs712_status = false;

// System status
bool mpu_status = false;
bool oled_status = false;
bool wifi_status = false;
unsigned long lastReadingTime = 0;
unsigned long lastAlertTime = 0;
unsigned long lastHttpPostTime = 0;

// Alert thresholds
#define VIBRATION_THRESHOLD_HIGH 1.1
#define VIBRATION_THRESHOLD_LOW 0.9
#define TEMP_THRESHOLD 50.0
#define CURRENT_THRESHOLD 2.0
#define FREQ_THRESHOLD_BEARING 50.0

// Alert flags
bool vibration_alert = false;
bool temp_alert = false;
bool current_alert = false;
bool freq_alert = false;

// FFT data array for plotting
float freq_bins[SAMPLES/2];
float mag_bins[SAMPLES/2];

// Web dashboard data
String jsonData = "";

// ============= SETUP FUNCTION =============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=================================");
  Serial.println("PREDICTIVE MAINTENANCE SYSTEM");
  Serial.println("WITH WEB DASHBOARD");
  Serial.println("=================================");
  
  // Initialize pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  
  // Initialize I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  Serial.println("✅ I2C Initialized");
  
  // Initialize OLED
  oled_status = initOLED();
  if (oled_status) {
    Serial.println("✅ OLED Initialized");
    showSplashScreen();
  } else {
    Serial.println("❌ OLED Failed - Check wiring");
  }
  
  // Initialize MPU6050
  mpu_status = initMPU6050();
  if (mpu_status) {
    Serial.println("✅ MPU6050 Initialized");
  } else {
    Serial.println("❌ MPU6050 Failed - Check wiring");
  }
  
  // Initialize DS18B20
  ds18b20.begin();
  ds18b20_status = true;
  Serial.println("✅ DS18B20 Initialized");
  
  // Initialize ACS712
  acs712_status = true;
  Serial.println("✅ ACS712 Initialized");
  
  // Connect to WiFi
  connectToWiFi();
  
  // Calculate sampling period
  samplingPeriod = round(1000000 * (1.0 / SAMPLING_FREQ));
  
  Serial.println("\n📊 System Ready - Reading Sensors...");
  Serial.println("=================================\n");
  
  // Quick LED/Buzzer test
  testAlerts();
  
  // Print FFT info
  Serial.println("\n🔊 FFT Settings:");
  Serial.print("   Samples: "); Serial.println(SAMPLES);
  Serial.print("   Sampling Freq: "); Serial.println(SAMPLING_FREQ);
  Serial.print("   Frequency Resolution: "); Serial.print(SAMPLING_FREQ / (float)SAMPLES, 2); Serial.println(" Hz");
  Serial.print("   Max Frequency: "); Serial.print(SAMPLING_FREQ/2); Serial.println(" Hz");
  Serial.println("=================================\n");
}

// ============= MAIN LOOP =============
void loop() {
  // Read all sensors
  readSensors();
  
  // Perform FFT analysis
  performFFT();
  
  // Check for alerts
  checkAlerts();
  
  // Update displays
  updateSerialOutput();
  if (oled_status) {
    updateOLED();
  }
  
  // Send data to web dashboard (every 2 seconds)
  if (millis() - lastHttpPostTime > 2000) {
    sendDataToWebDashboard();
    lastHttpPostTime = millis();
  }
  
  // Control outputs based on alerts
  controlOutputs();
  
  delay(100);  // Update every 100ms
}

// ============= WiFi FUNCTIONS =============
void connectToWiFi() {
  Serial.print("\n📶 Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifi_status = true;
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("   IP Address: ");
    Serial.println(WiFi.localIP());
    
    if (oled_status) {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("WiFi Connected");
      display.print("IP: ");
      display.println(WiFi.localIP());
      display.display();
      delay(2000);
    }
  } else {
    wifi_status = false;
    Serial.println("\n❌ WiFi Connection Failed!");
  }
}

// ============= HTTP FUNCTIONS =============
void sendDataToWebDashboard() {
  if (!wifi_status || WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ WiFi not connected");
    return;
  }
  
  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");
  
  // Create JSON document
  StaticJsonDocument<2000> doc;
  
  // Add sensor data
  doc["timestamp"] = millis();
  doc["vibration"] = vibration_magnitude;
  doc["dominant_freq"] = dominant_freq;
  doc["temperature"] = motor_temperature;
  doc["current"] = current_rms;
  doc["power"] = power;
  
  // Add alert status
  doc["vibration_alert"] = vibration_alert;
  doc["temp_alert"] = temp_alert;
  doc["current_alert"] = current_alert;
  doc["freq_alert"] = freq_alert;
  
  // Add FFT data (first 32 bins for spectrum)
  JsonArray fftData = doc.createNestedArray("fft");
  for (int i = 1; i < 32; i++) {
    fftData.add(mag_bins[i]);
  }
  
  // Add frequency bins
  JsonArray freqData = doc.createNestedArray("frequencies");
  for (int i = 1; i < 32; i++) {
    freqData.add(freq_bins[i]);
  }
  
  // Serialize JSON
  String jsonString;
  serializeJson(doc, jsonString);
  
  // Send HTTP POST request
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode > 0) {
    Serial.print("✅ Data sent to server. Response code: ");
    Serial.println(httpResponseCode);
  } else {
    Serial.print("❌ Error sending data. Code: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}

// ============= INITIALIZATION FUNCTIONS =============
bool initOLED() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    return false;
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  return true;
}

bool initMPU6050() {
  Wire.beginTransmission(MPU6050_ADDR);
  if (Wire.endTransmission() != 0) return false;
  
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x6B);  // PWR_MGMT_1
  Wire.write(0x00);  // Wake up
  Wire.endTransmission();
  
  // Configure accelerometer range (±2g)
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x1C);  // ACCEL_CONFIG
  Wire.write(0x00);  // ±2g
  Wire.endTransmission();
  
  // Set DLPF to 44Hz (for anti-aliasing)
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x1A);  // CONFIG
  Wire.write(0x03);  // 44Hz low pass filter
  Wire.endTransmission();
  
  delay(100);
  return true;
}

// ============= SENSOR READING FUNCTIONS =============
void readSensors() {
  if (mpu_status) {
    readMPU6050();
  }
  
  if (millis() - lastReadingTime > 1000) {
    readDS18B20();
    readACS712();
    lastReadingTime = millis();
  }
}

void readMPU6050() {
  int16_t ax_raw, ay_raw, az_raw, temp_raw;
  
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU6050_ADDR, 14);
  
  if (Wire.available() >= 14) {
    ax_raw = (Wire.read() << 8) | Wire.read();
    ay_raw = (Wire.read() << 8) | Wire.read();
    az_raw = (Wire.read() << 8) | Wire.read();
    temp_raw = (Wire.read() << 8) | Wire.read();
    
    // Skip gyro data
    Wire.read(); Wire.read();
    Wire.read(); Wire.read();
    Wire.read(); Wire.read();
    
    ax = ax_raw / 16384.0;
    ay = ay_raw / 16384.0;
    az = az_raw / 16384.0;
    
    vibration_magnitude = sqrt(ax*ax + ay*ay + az*az);
    mpu_temp = (temp_raw / 340.0) + 36.53;
  }
}

void readDS18B20() {
  ds18b20.requestTemperatures();
  float temp = ds18b20.getTempCByIndex(0);
  
  if (temp != DEVICE_DISCONNECTED_C) {
    motor_temperature = temp;
    ds18b20_status = true;
  } else {
    ds18b20_status = false;
  }
}

void readACS712() {
  // Read multiple samples for RMS calculation
  const int samples = 100;
  float sum_squared = 0;
  
  for (int i = 0; i < samples; i++) {
    int adc_value = analogRead(ACS712_PIN);
    float voltage = (adc_value / (float)ADC_RESOLUTION) * ACS712_VREF;
    float current = (voltage - (ACS712_VREF / 2)) / ACS712_SENSITIVITY;
    sum_squared += current * current;
    delayMicroseconds(100);  // Small delay between samples
  }
  
  float rms_current = sqrt(sum_squared / samples);
  
  // Filter out noise (assume current below 0.1A is zero)
  if (rms_current < 0.1) {
    current_rms = 0;
  } else {
    current_rms = rms_current;
  }
  
  // Calculate power (assuming 230V AC)
  power = current_rms * 230.0;
}

// ============= FFT FUNCTIONS =============
void performFFT() {
  if (!mpu_status) return;
  
  // Collect samples for FFT
  for (int i = 0; i < SAMPLES; i++) {
    microSeconds = micros();
    
    // Read Z-axis acceleration (main vibration axis)
    vReal[i] = readAccelZ();
    vImag[i] = 0;
    
    // Maintain sampling frequency
    while (micros() - microSeconds < samplingPeriod) {
      // Wait
    }
  }
  
  // Perform FFT
  FFT.windowing(vReal, SAMPLES, FFT_WIN_TYP_HAMMING, FFT_FORWARD);
  FFT.compute(vReal, vImag, SAMPLES, FFT_FORWARD);
  FFT.complexToMagnitude(vReal, vImag, SAMPLES);
  
  // Find dominant frequency
  dominant_freq = FFT.majorPeak(vReal, SAMPLES, SAMPLING_FREQ);
  
  // Find peak magnitude
  peak_magnitude = 0;
  for (int i = 1; i < SAMPLES/2; i++) {
    if (vReal[i] > peak_magnitude) {
      peak_magnitude = vReal[i];
    }
  }
  
  // Store frequency bins and magnitudes for plotting
  float freq_resolution = SAMPLING_FREQ / (float)SAMPLES;
  for (int i = 0; i < SAMPLES/2; i++) {
    freq_bins[i] = i * freq_resolution;
    mag_bins[i] = vReal[i];
  }
}

float readAccelZ() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x3F);  // ACCEL_ZOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom(MPU6050_ADDR, 2);
  
  if (Wire.available() >= 2) {
    int16_t accelZ = (Wire.read() << 8) | Wire.read();
    return accelZ / 16384.0;  // Convert to g
  }
  return 0;
}

// ============= ALERT FUNCTIONS =============
void checkAlerts() {
  vibration_alert = false;
  temp_alert = false;
  current_alert = false;
  freq_alert = false;
  
  if (mpu_status) {
    if (vibration_magnitude > VIBRATION_THRESHOLD_HIGH || 
        vibration_magnitude < VIBRATION_THRESHOLD_LOW) {
      vibration_alert = true;
    }
    
    // Check for bearing fault frequencies
    if (dominant_freq > FREQ_THRESHOLD_BEARING && peak_magnitude > 0.2) {
      freq_alert = true;
    }
  }
  
  if (ds18b20_status && motor_temperature > TEMP_THRESHOLD) {
    temp_alert = true;
  }
  
  if (acs712_status && current_rms > CURRENT_THRESHOLD) {
    current_alert = true;
  }
}

void controlOutputs() {
  if (vibration_alert || temp_alert || current_alert || freq_alert) {
    digitalWrite(LED_PIN, HIGH);
    
    if (millis() - lastAlertTime > 1000) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(100);
      digitalWrite(BUZZER_PIN, LOW);
      lastAlertTime = millis();
    }
  } else {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void testAlerts() {
  Serial.println("Testing alerts...");
  digitalWrite(LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  delay(500);
}

// ============= DISPLAY FUNCTIONS =============
void showSplashScreen() {
  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  display.setCursor(20, 15);
  display.println("Predictive");
  display.setCursor(25, 25);
  display.println("Maintenance");
  display.setCursor(25, 40);
  display.println("System v2.0");
  display.display();
  delay(2000);
}

void updateOLED() {
  display.clearDisplay();
  
  // Title bar
  display.fillRect(0, 0, SCREEN_WIDTH, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(25, 2);
  display.print("MOTOR MONITOR");
  
  display.setTextColor(SSD1306_WHITE);
  
  // Line 1: Vibration
  display.setCursor(0, 12);
  display.print("VIB:");
  display.setCursor(35, 12);
  display.print(vibration_magnitude, 2);
  display.print("g");
  
  // Line 2: Frequency
  display.setCursor(0, 22);
  display.print("FREQ:");
  display.setCursor(35, 22);
  display.print(dominant_freq, 0);
  display.print("Hz");
  
  // Line 3: Temperature
  display.setCursor(0, 32);
  display.print("TEMP:");
  display.setCursor(35, 32);
  if (ds18b20_status) {
    display.print(motor_temperature, 1);
    display.print("C");
  } else {
    display.print("ERR");
  }
  
  // Line 4: Current
  display.setCursor(0, 42);
  display.print("CURR:");
  display.setCursor(35, 42);
  if (acs712_status) {
    display.print(current_rms, 2);
    display.print("A");
  } else {
    display.print("ERR");
  }
  
  // Status line
  display.setCursor(0, 54);
  display.print("STS:");
  if (vibration_alert || temp_alert || current_alert || freq_alert) {
    display.setCursor(30, 54);
    display.print("ALERT!");
    display.fillRect(80, 52, 40, 10, SSD1306_WHITE);
  } else {
    display.setCursor(30, 54);
    display.print("NORMAL");
    display.drawRect(80, 52, 40, 10, SSD1306_WHITE);
  }
  
  // WiFi indicator
  if (wifi_status) {
    display.fillRect(115, 54, 8, 8, SSD1306_WHITE);
  } else {
    display.drawRect(115, 54, 8, 8, SSD1306_WHITE);
  }
  
  display.display();
}

void updateSerialOutput() {
  static unsigned long lastSerialUpdate = 0;
  
  if (millis() - lastSerialUpdate > 2000) {
    lastSerialUpdate = millis();
    
    Serial.println("\n╔════════════════════════════════════════════╗");
    Serial.println("║        PREDICTIVE MAINTENANCE DATA         ║");
    Serial.println("╠════════════════════════════════════════════╣");
    
    // Vibration Data
    Serial.println("║ VIBRATION ANALYSIS:");
    if (mpu_status) {
      Serial.print("║   Vibration: ");
      printFormatted(vibration_magnitude, 6);
      Serial.print("g");
      printSpaces(28 - String(vibration_magnitude, 2).length());
      Serial.println("║");
      
      Serial.print("║   Dominant Freq: ");
      printFormatted(dominant_freq, 5);
      Serial.print("Hz");
      printSpaces(24 - String(dominant_freq, 1).length());
      Serial.println("║");
    } else {
      Serial.println("║   ❌ MPU6050 NOT CONNECTED                ║");
    }
    
    // Temperature Data
    Serial.println("║ TEMPERATURE (DS18B20):");
    if (ds18b20_status) {
      Serial.print("║   Motor Temp: ");
      printFormatted(motor_temperature, 5);
      Serial.print("°C");
      printSpaces(28 - String(motor_temperature, 1).length());
      Serial.println("║");
    } else {
      Serial.println("║   ❌ DS18B20 NOT CONNECTED                ║");
    }
    
    // Current Data
    Serial.println("║ CURRENT (ACS712):");
    if (acs712_status) {
      Serial.print("║   Current: ");
      printFormatted(current_rms, 6);
      Serial.print("A");
      printSpaces(30 - String(current_rms, 2).length());
      Serial.println("║");
      
      Serial.print("║   Power: ");
      printFormatted(power, 7);
      Serial.print("W");
      printSpaces(31 - String(power, 1).length());
      Serial.println("║");
    } else {
      Serial.println("║   ❌ ACS712 NOT CONNECTED                 ║");
    }
    
    // Alert Status
    Serial.println("╠════════════════════════════════════════════╣");
    Serial.print("║ System Status: ");
    if (vibration_alert || temp_alert || current_alert || freq_alert) {
      Serial.print("🔴 ALERT");
      printSpaces(22 - 6);
    } else {
      Serial.print("🟢 NORMAL");
      printSpaces(22 - 7);
    }
    Serial.println("║");
    
    if (vibration_alert) {
      Serial.println("║   ⚠️  Abnormal Vibration Detected         ║");
    }
    if (freq_alert) {
      Serial.println("║   ⚠️  Bearing Fault Possible              ║");
    }
    if (temp_alert) {
      Serial.println("║   ⚠️  High Temperature Detected           ║");
    }
    if (current_alert) {
      Serial.println("║   ⚠️  High Current Detected               ║");
    }
    
    Serial.println("╚════════════════════════════════════════════╝");
    
    // Print WiFi status
    Serial.print("\n📶 WiFi: ");
    if (wifi_status) {
      Serial.print("Connected to ");
      Serial.println(ssid);
    } else {
      Serial.println("Disconnected");
    }
  }
}

// ============= HELPER FUNCTIONS =============
void printFormatted(float value, int width) {
  Serial.print(value, 2);
  int printed = String(value, 2).length();
  for (int i = printed; i < width; i++) {
    Serial.print(" ");
  }
}

void printSpaces(int count) {
  for (int i = 0; i < count; i++) {
    Serial.print(" ");
  }
}