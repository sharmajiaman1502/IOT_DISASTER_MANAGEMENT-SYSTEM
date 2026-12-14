// 1. BLYNK CREDENTIALS (Replace these 3 lines with your Blynk Cloud Template details)
#define BLYNK_TEMPLATE_ID "TMPL3wlv1Lnst"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN "Xem1crsXzEPRPCF7kcJsGLM8qpyczmMT"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "BluetoothSerial.h"
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>

// 2. PHONE HOTSPOT CREDENTIALS (Replace with your mobile hotspot name & password)
char ssid[] = "OnePlus 8T";
char pass[] = "Aryan@1234";

// 3. EXACT GPIO PINS MATCHING YOUR WIRING
// L298N Rover Motor Pins
#define IN1 12  // Left Motors
#define IN2 13  // Left Motors
#define IN3 14  // Right Motors
#define IN4 25  // Right Motors


#define TRIG_PIN 5      // HC-SR04 Trig
#define ECHO_PIN 18     // HC-SR04 Echo
#define SOIL_PIN 34     // Soil Moisture A0
#define GAS_PIN 35      // MQ-2 Gas Sensor A0
#define DHT_PIN 4       // DHT11 Data
#define BUZZER_PIN 26   // Active Buzzer +
#define LED_PIN 27      // Red LED + (via 220 ohm resistor)

DHT dht(DHT_PIN, DHT11);
Adafruit_MPU6050 mpu;
BluetoothSerial SerialBT;
BlynkTimer timer;

bool isMoving = false;
bool mpuReady = false;

// Rover Steering Function (0=Stop, 1=Forward, 2=Backward, 3=Left, 4=Right)
void moveRover(int dir) {
  isMoving = (dir != 0);
  if (dir == 1) { // Forward
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  } else if (dir == 2) { // Backward
    digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  } else if (dir == 3) { // Turn Left (Skid Steer)
    digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  } else if (dir == 4) { // Turn Right (Skid Steer)
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
  } else { // Stop
    digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);
  }
}

// Receive Steering Commands from Blynk App (Virtual Pin V5)
BLYNK_WRITE(V5) {
  int command = param.asInt();
  moveRover(command);
}

// Read All 5 Sensors & Check Disaster Thresholds Every 1.5 Seconds
void checkDisasters() {
  // 1. Read Temperature (DHT11)
  float temp = dht.readTemperature();
  if (isnan(temp)) temp = 0.0;

  // 2. Read Flood Water Distance in cm (HC-SR04)
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  int waterDist = (duration > 0) ? (duration * 0.034 / 2) : 999;

  // 3. Read Soil Moisture % & Smoke/Gas Level
  int soilRaw = analogRead(SOIL_PIN);
  int soilPercent = constrain(map(soilRaw, 4095, 1200, 0, 100), 0, 70);
  int smokeLevel = analogRead(GAS_PIN);

  // 4. Read Vibration / Tilt (MPU6050)
  float accelDiff = 0.0;
  if (mpuReady) {
    sensors_event_t a, g, temp_mpu;
    mpu.getEvent(&a, &g, &temp_mpu);
    float totalAccel = sqrt(sq(a.acceleration.x) + sq(a.acceleration.y) + sq(a.acceleration.z));
    accelDiff = abs(totalAccel - 9.8);
  }

  // 5. Evaluate Disaster Thresholds
  String status = "SAFE: Normal";
  bool danger = false;

  if (waterDist > 0 && waterDist < 12) {
    status = "ALERT: Flood / Water Ahead!";
    danger = true;
  } else if (!isMoving && accelDiff > 3.0) {
    status = "ALERT: Earthquake Tremor!";
    danger = true;
  } else if (soilPercent > 80) {
    status = "ALERT: Landslide Soil Risk!";
    danger = true;
  } else if (smokeLevel > 1200|| temp > 29.0) {
    status = "ALERT: Fire / Gas Leak!";
    danger = true;
  }

  // Auto-Stop Rover & Sound Alarm on Danger
  if (danger) {
    moveRover(0);
  }
  digitalWrite(BUZZER_PIN, danger ? HIGH : LOW);
  digitalWrite(LED_PIN, danger ? HIGH : LOW);

  // Print Live Values to PC Serial Monitor & Phone Bluetooth Backup
  String logMsg = status + " | Temp:" + String(temp, 1) + "C | Water:" + String(waterDist) + "cm | Soil:" + String(soilPercent) + "% | Gas:" + String(smokeLevel);
  Serial.println(logMsg);
  SerialBT.println(logMsg);

  // Send Live Data to Blynk Cloud Dashboard
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, temp);
    Blynk.virtualWrite(V1, waterDist);
    Blynk.virtualWrite(V2, soilPercent);
    Blynk.virtualWrite(V3, smokeLevel);
    Blynk.virtualWrite(V4, status);
  }
}

void setup() {
  Serial.begin(115200);
  SerialBT.begin("Disaster_Rover_BT"); // Phone Bluetooth pairing name

  // Setup Motor & Alert Pins
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT); pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT); pinMode(LED_PIN, OUTPUT);
  moveRover(0); // Keep wheels stopped at startup

  // Initialize Sensors
  dht.begin();
  Wire.begin(21, 22); // SDA = D21, SCL = D22
  if (mpu.begin()) {
    mpuReady = true;
    Serial.println("MPU6050 Connected!");
  } else {
    Serial.println("MPU6050 Not Found - Check SDA/SCL wiring!");
  }

  // Start Wi-Fi & Blynk (Non-blocking so Bluetooth still works without internet)
  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);
  timer.setInterval(1500L, checkDisasters);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  // Listen for Phone Bluetooth Steering Commands (F, B, L, R, S)
  if (SerialBT.available()) {
    char cmd = SerialBT.read();
    if (cmd == 'F' || cmd == 'f') moveRover(1);
    else if (cmd == 'B' || cmd == 'b') moveRover(2);
    else if (cmd == 'L' || cmd == 'l') moveRover(3);
    else if (cmd == 'R' || cmd == 'r') moveRover(4);
    else if (cmd == 'S' || cmd == 's') moveRover(0);
  }

  timer.run();
}