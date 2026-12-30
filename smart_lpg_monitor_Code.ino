#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "HX711.h"

// 1. HX711 Load Cell Pins
#define DT_PIN  7
#define SCK_PIN 8

// 2. LEDs, Buzzer, and Pushbutton Pins
const int greenLED = 2;   // High gas level indicator (>= 9.0g)
const int blueLED  = 3;   // Moderate gas level indicator (2.1g to 8.9g)
const int redLED   = 4;   // Low gas level indicator (0.0g to 2.0g)
const int buzzer   = 5;   // Low gas alarm (<= 2.0g)
const int button   = 6;   // Tare / Zero reset button

// 3. LCD pointer (Auto-detects address 0x27 or 0x3F in setup)
LiquidCrystal_I2C* lcd = nullptr;
HX711 scale;

// Calibration factor matching current mechanical setup
float calibration_factor = 420.0;

// Strict non-overlapping thresholds (in grams at factor 420.0)
const float THRESHOLD_HIGH = 9.0;  // >= 9.0g -> HIGH (Green LED only)
const float THRESHOLD_LOW  = 2.0;  // <= 2.0g -> LOW (Red LED + Buzzer); > 2.0g (2.1g+) -> MODERATE (Blue LED only)

// Gas capacity and daily consumption parameters for refill prediction
const float FULL_GAS_GRAMS   = 14.0; // Reference weight for 100% full gas capacity
const float DAILY_USAGE_RATE = 1.75; // Estimated daily gas consumption

// Helper function to automatically scan and find the I2C LCD address
byte findLCDAddress() {
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      return addr;
    }
  }
  return 0x27; // Default fallback address if scan fails
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  // Configure output and input pins
  pinMode(greenLED, OUTPUT);
  pinMode(blueLED, OUTPUT);
  pinMode(redLED, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(button, INPUT_PULLUP);

  // Auto-detect new LCD I2C address
  byte lcdAddress = findLCDAddress();
  Serial.print("[LCD] Detected I2C Address: 0x");
  Serial.println(lcdAddress, HEX);

  lcd = new LiquidCrystal_I2C(lcdAddress, 16, 2);

  // Initialize and test the new LCD display
  lcd->init();
  lcd->backlight();
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print("New LCD Test OK!");
  lcd->setCursor(0, 1);
  lcd->print("Addr: 0x");
  lcd->print(lcdAddress, HEX);
  delay(2000);

  // Startup welcome message
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print("LPG Gas Monitor");
  lcd->setCursor(0, 1);
  lcd->print("Starting...");

  // Startup LED and Buzzer self-test (one at a time)
  digitalWrite(greenLED, HIGH); delay(300); digitalWrite(greenLED, LOW);
  digitalWrite(blueLED, HIGH);  delay(300); digitalWrite(blueLED, LOW);
  digitalWrite(redLED, HIGH);
  tone(buzzer, 1000);           delay(300);
  digitalWrite(redLED, LOW);
  noTone(buzzer);

  // Initialize HX711 module
  scale.begin(DT_PIN, SCK_PIN);
  if (!scale.wait_ready_timeout(1500)) {
    lcd->clear();
    lcd->print("Sensor Error!");
    Serial.println("[ERROR] HX711 not detected! Check Pin 7 and Pin 8.");
    while (true);
  }

  // Zero (Tare) the empty scale on startup
  lcd->clear();
  lcd->setCursor(0, 0);
  lcd->print("Calibrating...");
  lcd->setCursor(0, 1);
  lcd->print("Do not touch");
  delay(2500);

  scale.set_scale(calibration_factor);
  scale.tare(25); // Set empty platform weight to 0.0 g

  lcd->clear();
  Serial.println("=== LPG Gas Monitor Ready! ===");
}

void loop() {
  // Reset zero (Tare) when pushbutton is pressed
  if (digitalRead(button) == LOW) {
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print("Resetting Zero..");
    scale.tare(20);
    delay(500);
    lcd->clear();
  }

  // Non-blocking live weight read to prevent loop from hanging
  static float weight = 0.0;
  if (scale.is_ready()) {
    // Average 3 readings for faster response when cylinder is placed or removed
    float raw = scale.get_units(3);
    if (raw < 0.3) {
      weight = 0.0; // Deadband: clamp noise and minor drift below 0.3 g to 0.0 g
    } else {
      weight = raw;
    }
  } else {
    Serial.println("[ALERT] HX711 NOT READY! Check wires.");
    return;
  }

  // Calculate remaining gas percentage
  int percent = (weight / FULL_GAS_GRAMS) * 100;
  if (percent > 100) percent = 100;
  if (percent < 0) percent = 0;

  // Calculate estimated remaining days based on daily consumption rate
  int estDays = ceil(weight / DAILY_USAGE_RATE);
  if (weight <= 0.2) {
    estDays = 0;
  }

  String levelText = "";

  // Strictly one LED active at any time
  if (weight >= THRESHOLD_HIGH) {
    // HIGH GAS (>= 9.0g, unlimited max) -> Green LED ONLY
    levelText = "HIGH    ";
    digitalWrite(greenLED, HIGH);
    digitalWrite(blueLED, LOW);
    digitalWrite(redLED, LOW);
    noTone(buzzer);
  } 
  else if (weight > THRESHOLD_LOW) {
    // MODERATE GAS (2.1g to 8.9g) -> Blue LED ONLY
    levelText = "MODERATE";
    digitalWrite(greenLED, LOW);
    digitalWrite(blueLED, HIGH);
    digitalWrite(redLED, LOW);
    noTone(buzzer);
  } 
  else {
    // LOW GAS (0.0g to 2.0g) -> Red LED ONLY + Buzzer alert
    levelText = "LOW!    ";
    digitalWrite(greenLED, LOW);
    digitalWrite(blueLED, LOW);
    digitalWrite(redLED, HIGH);
    
    // Intermittent beep alert
    tone(buzzer, 1200);
    delay(150);
    noTone(buzzer);
  }

  // Update Line 1 of 16x2 LCD: Status and Remaining Days
  lcd->setCursor(0, 0);
  lcd->print(levelText);
  lcd->setCursor(9, 0);
  lcd->print("Est:");
  lcd->print(estDays);
  lcd->print("d   ");

  // Update Line 2 of 16x2 LCD: Gas Percentage and Weight
  lcd->setCursor(0, 1);
  lcd->print("Gas:");
  lcd->print(percent);
  lcd->print("% (");
  lcd->print(weight, 1);
  lcd->print("g)   ");

  // Print detailed output to Serial Monitor
  Serial.print("Reading: ");
  Serial.print(weight, 1);
  Serial.print(" g | Gas: ");
  Serial.print(percent);
  Serial.print("% | Est. Days: ");
  Serial.print(estDays);
  Serial.print(" | Status: ");
  Serial.println(levelText);

  delay(350);
}