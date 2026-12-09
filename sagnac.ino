#include <ArduinoBLE.h>
#include <Arduino_BMI270_BMM150.h>
#include <math.h>

// ============================================================
// Fiber-optic Sagnac Interferometer
// Arduino Nano 33 BLE Rev2
//
// A0: Photodiode 1
// A1: Photodiode 2
// IMU: Angular velocity around z-axis
//
// Sampling: approximately 100 Hz
// Averaging: 1 second
//
// Bluetooth interfaces:
//   Nordic UART: ASCII CSV data
//   Sagnac service: binary data for phyphox
// ============================================================

// ---------------- Configuration ----------------

const int PD1_PIN = A0;
const int PD2_PIN = A1;

const float ADC_VREF = 3.3f;
const float ADC_MAX = 4095.0f;

const unsigned long SAMPLE_INTERVAL = 10;
const unsigned long REPORT_INTERVAL = 1000;
const unsigned long CALIBRATION_TIME = 5000;

// Photodiode calibration parameters

const float PD1_OFFSET = 0.0f;
const float PD2_OFFSET = 0.0f;

const float PD1_GAIN = 1.0f;
const float PD2_GAIN = 1.0f;

// Change to -1 to reverse rotation sign

const float GYRO_SIGN = 1.0f;

// ============================================================
// Nordic UART Service
// Serial Bluetooth Terminal
// ============================================================

BLEService uartService(
  "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
);

BLECharacteristic txCharacteristic(
  "6E400003-B5A3-F393-E0A9-E50E24DCCA9E",
  BLENotify,
  20
);

BLECharacteristic rxCharacteristic(
  "6E400002-B5A3-F393-E0A9-E50E24DCCA9E",
  BLEWrite | BLEWriteWithoutResponse,
  20
);

// ============================================================
// Sagnac binary service
// Standalone phyphox experiment
// ============================================================

BLEService sagnacService(
  "7b9e0001-8c21-4b65-a9e0-53d0a6c10001"
);

BLECharacteristic sagnacData(
  "7b9e0002-8c21-4b65-a9e0-53d0a6c10001",
  BLERead | BLENotify,
  20
);

// ============================================================
// Global variables
// ============================================================

float gyroOffset = 0.0f;

double sumV1 = 0.0;
double sumV2 = 0.0;
double sumGyro = 0.0;

unsigned long nVoltage = 0;
unsigned long nGyro = 0;

unsigned long startTime;
unsigned long lastSample;
unsigned long lastReport;

bool gyroSaturated = false;
bool headerSent = false;

const char CSV_HEADER[] =
  "time_s,PD1_V,PD2_V,frequency_Hz,asymmetry\n";

// ============================================================
// Bluetooth initialization
// ============================================================

void setupBluetooth() {

  if (!BLE.begin()) {

    Serial.println("ERROR: BLE initialization failed.");

    while (true) {
      delay(1000);
    }
  }

  BLE.setLocalName("Sagnac");
  BLE.setDeviceName("Sagnac");

  // Nordic UART service

  BLE.setAdvertisedService(uartService);

  uartService.addCharacteristic(txCharacteristic);
  uartService.addCharacteristic(rxCharacteristic);

  BLE.addService(uartService);

  // Binary service for phyphox

  sagnacService.addCharacteristic(sagnacData);

  BLE.addService(sagnacService);

  // Initialize binary characteristic

  float initialData[5] = {0, 0, 0, 0, 0};

  sagnacData.writeValue(
    (const uint8_t*)initialData,
    sizeof(initialData)
  );

  // Start advertising

  BLE.advertise();

  Serial.println("Bluetooth initialized.");
  Serial.println("Advertising as Sagnac.");
  Serial.println("Nordic UART and binary services ready.");
}

// ============================================================
// Send ASCII text via Nordic UART
// ============================================================

void sendBLE(const char* message) {

  if (!BLE.connected() ||
      !txCharacteristic.subscribed()) {
    return;
  }

  size_t length = strlen(message);
  size_t position = 0;

  while (position < length) {

    if (!BLE.connected() ||
        !txCharacteristic.subscribed()) {
      return;
    }

    size_t chunk = length - position;

    if (chunk > 20) {
      chunk = 20;
    }

    txCharacteristic.writeValue(
      (const uint8_t*)(message + position),
      chunk
    );

    position += chunk;

    BLE.poll();
    delay(10);
  }
}

// ============================================================
// Send binary data to phyphox
// ============================================================

void sendPhyphox(
  float t,
  float v1,
  float v2,
  float frequency,
  float asymmetry
) {

  if (!BLE.connected() ||
      !sagnacData.subscribed()) {
    return;
  }

  // Five 32-bit floats = 20 bytes

  float data[5] = {
    t,
    v1,
    v2,
    frequency,
    asymmetry
  };

  sagnacData.writeValue(
    (const uint8_t*)data,
    sizeof(data)
  );
}

// ============================================================
// Gyroscope calibration
// ============================================================

bool calibrateGyroscope() {

  float gx, gy, gz;
  double sum = 0.0;
  unsigned long count = 0;

  Serial.println("Calibrating gyroscope...");
  Serial.println("Keep the platform stationary.");

  digitalWrite(LED_BUILTIN, HIGH);

  unsigned long t0 = millis();

  while (millis() - t0 < CALIBRATION_TIME) {

    BLE.poll();

    if (IMU.gyroscopeAvailable()) {

      if (IMU.readGyroscope(gx, gy, gz)) {
        sum += gz;
        count++;
      }
    }

    delay(1);
  }

  if (count == 0) {
    return false;
  }

  gyroOffset = sum / count;

  digitalWrite(LED_BUILTIN, LOW);

  Serial.print("Gyroscope offset (deg/s): ");
  Serial.println(gyroOffset, 6);

  return true;
}

// ============================================================
// Arduino setup
// ============================================================

void setup() {

  Serial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PD1_PIN, INPUT);
  pinMode(PD2_PIN, INPUT);

  analogReadResolution(12);

  // Initialize Bluetooth first

  setupBluetooth();

  // Initialize IMU

  if (!IMU.begin()) {

    Serial.println("ERROR: IMU initialization failed.");

    while (true) {
      BLE.poll();
      delay(100);
    }
  }

  Serial.print("Gyroscope sampling rate (Hz): ");
  Serial.println(IMU.gyroscopeSampleRate());

  // Calibrate gyroscope

  if (!calibrateGyroscope()) {

    Serial.println("ERROR: Gyroscope calibration failed.");

    while (true) {
      BLE.poll();
      delay(100);
    }
  }

  startTime = millis();
  lastSample = startTime;
  lastReport = startTime;

  Serial.println("Sagnac experiment ready.");
  Serial.print(CSV_HEADER);
}

// ============================================================
// Main acquisition loop
// ============================================================

void loop() {

  BLE.poll();

  unsigned long now = millis();

  // Reset CSV header flag after disconnection

  if (!BLE.connected() ||
      !txCharacteristic.subscribed()) {
    headerSent = false;
  }

  // ----------------------------------------------------------
  // Sample photodiodes at approximately 100 Hz
  // ----------------------------------------------------------

  if (now - lastSample >= SAMPLE_INTERVAL) {

    lastSample = now;

    float v1 = analogRead(PD1_PIN) * ADC_VREF / ADC_MAX;
    float v2 = analogRead(PD2_PIN) * ADC_VREF / ADC_MAX;

    sumV1 += v1;
    sumV2 += v2;

    nVoltage++;
  }

  // ----------------------------------------------------------
  // Read gyroscope
  // ----------------------------------------------------------

  if (IMU.gyroscopeAvailable()) {

    float gx, gy, gz;

    if (IMU.readGyroscope(gx, gy, gz)) {

      if (fabsf(gz) >= 1990.0f) {
        gyroSaturated = true;
      }

      sumGyro += GYRO_SIGN * (gz - gyroOffset);

      nGyro++;
    }
  }

  // ----------------------------------------------------------
  // Average and report once per second
  // ----------------------------------------------------------

  if (now - lastReport >= REPORT_INTERVAL) {

    if (nVoltage > 0) {

      // Timestamp at center of averaging interval

      float t = (
        (lastReport - startTime)
        + 0.5f * (now - lastReport)
      ) / 1000.0f;

      // Average photodiode voltages

      float v1 = sumV1 / nVoltage;
      float v2 = sumV2 / nVoltage;

      // Signed rotation frequency in Hz

      float frequency = NAN;

      if (nGyro > 0 && !gyroSaturated) {
        frequency = (sumGyro / nGyro) / 360.0f;
      }

      // Corrected photodiode intensities

      float i1 = PD1_GAIN * (v1 - PD1_OFFSET);
      float i2 = PD2_GAIN * (v2 - PD2_OFFSET);

      // Normalized photodiode difference

      float asymmetry = NAN;

      if (i1 + i2 > 0.001f) {
        asymmetry = (i1 - i2) / (i1 + i2);
      }

      // ------------------------------------------------------
      // Construct CSV record
      // ------------------------------------------------------

      char record[128];

      snprintf(
        record,
        sizeof(record),
        "%.3f,%.6f,%.6f,%.6f,%.6f\n",
        t,
        v1,
        v2,
        frequency,
        asymmetry
      );

      // ------------------------------------------------------
      // USB serial output
      // ------------------------------------------------------

      Serial.print(record);

      // ------------------------------------------------------
      // Binary Bluetooth output for phyphox
      // ------------------------------------------------------

      sendPhyphox(
        t,
        v1,
        v2,
        frequency,
        asymmetry
      );

      // ------------------------------------------------------
      // ASCII Bluetooth output for Serial Bluetooth Terminal
      // ------------------------------------------------------

      if (BLE.connected() &&
          txCharacteristic.subscribed()) {

        if (!headerSent) {
          sendBLE(CSV_HEADER);
          headerSent = true;
        }

        sendBLE(record);
      }

      // Toggle acquisition LED

      digitalWrite(
        LED_BUILTIN,
        !digitalRead(LED_BUILTIN)
      );
    }

    // Reset averaging accumulators

    sumV1 = 0.0;
    sumV2 = 0.0;
    sumGyro = 0.0;

    nVoltage = 0;
    nGyro = 0;

    gyroSaturated = false;

    lastReport = now;
  }

  delay(1);
}
