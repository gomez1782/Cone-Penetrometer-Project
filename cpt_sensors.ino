#include <Wire.h>
#include "HX711.h"
#include "Adafruit_VL53L0X.h"

// ESP32-S3 Pin Definitions
#define LOADCELL_DOUT_PIN  4
#define LOADCELL_SCK_PIN   5
#define I2C_SDA_PIN        8
#define I2C_SCL_PIN        9

HX711 scale;
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// Calibration factor (we will tune this with a 1 kg known weight in Phase 2)
float calibration_factor = -21000.0; 
float initial_distance_mm = 0.0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Initialize I2C on ESP32-S3 pins 8 & 9 for Laser ToF sensor
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (!lox.begin()) {
    Serial.println("ERROR: Failed to boot VL53L0X laser sensor. Check wiring!");
    while (1);
  }

  // Initialize HX711 Load Cell Amplifier
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale(calibration_factor);
  scale.tare(); // Zero out the scale with no load

  // Capture starting height (0 mm reference at soil surface)
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);
  if (measure.RangeStatus != 4) {
    initial_distance_mm = measure.RangeMilliMeter;
  }

  Serial.println("READY: depth_mm,force_N");
}

void loop() {
  // 1. Read Load Cell (convert kg to Newtons: 1 kg = 9.80665 N)
  float weight_kg = scale.get_units(3); // 3-sample average for cleaner signal
  float force_N = weight_kg * 9.80665;
  if (force_N < 0) force_N = 0.0;

  // 2. Read Laser Distance Sensor (penetration depth = starting height - current height)
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);
  float depth_mm = 0.0;
  if (measure.RangeStatus != 4) {
    depth_mm = initial_distance_mm - measure.RangeMilliMeter;
    if (depth_mm < 0) depth_mm = 0.0;
  }

  // 3. Stream CSV line to Python at ~10 Hz
  Serial.print(depth_mm, 1);
  Serial.print(",");
  Serial.println(force_N, 2);

  delay(100);
}
