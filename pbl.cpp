#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// LCD: I2C address 0x27, 20 columns, 4 rows
LiquidCrystal_I2C lcd(0x27, 20, 4);

// HC-05: Arduino RX = D2, TX = D3
SoftwareSerial bluetooth(2, 3);

// Pin configuration
const int moisturePin = A0;
const int relayPin = 8;
const int greenLED = 9;
const int redLED = 10;

// Adjust these after testing your own sensor
const int DRY_VALUE = 800;
const int WET_VALUE = 350;
const int MOISTURE_THRESHOLD = 35;

// Most relay modules are active LOW
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

bool autoMode = true;
bool pumpOn = false;

unsigned long lastUpdate = 0;

int readMoisture() {
  int raw = analogRead(moisturePin);
  int percent = map(raw, DRY_VALUE, WET_VALUE, 0, 100);
  return constrain(percent, 0, 100);
}

void setPump(bool state) {
  pumpOn = state;
  digitalWrite(relayPin, state ? RELAY_ON : RELAY_OFF);
}

void showStatus(int moisture) {
  lcd.setCursor(0, 0);
  lcd.print("Smart Irrigation   ");

  lcd.setCursor(0, 1);
  lcd.print("Moisture: ");
  lcd.print(moisture);
  lcd.print("%       ");

  lcd.setCursor(0, 2);
  lcd.print("Pump: ");
  lcd.print(pumpOn ? "ON " : "OFF");
  lcd.print(" Mode: ");
  lcd.print(autoMode ? "AUTO  " : "MANUAL");

  lcd.setCursor(0, 3);
  lcd.print(moisture < MOISTURE_THRESHOLD
                ? "Soil: DRY           "
                : "Soil: MOIST         ");

  digitalWrite(redLED,
               moisture < MOISTURE_THRESHOLD ? HIGH : LOW);
  digitalWrite(greenLED,
               moisture >= MOISTURE_THRESHOLD ? HIGH : LOW);
}

void sendStatus(int moisture) {
  bluetooth.print("Moisture: ");
  bluetooth.print(moisture);
  bluetooth.print("% | Pump: ");
  bluetooth.print(pumpOn ? "ON" : "OFF");
  bluetooth.print(" | Mode: ");
  bluetooth.println(autoMode ? "AUTO" : "MANUAL");
}

void setup() {
  pinMode(relayPin, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(redLED, OUTPUT);

  setPump(false);

  Serial.begin(9600);
  bluetooth.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Irrigation");
  lcd.setCursor(0, 1);
  lcd.print("System Starting...");
  delay(1500);
  lcd.clear();

  Serial.println("Smart Irrigation Ready");
  bluetooth.println("Smart Irrigation Ready");
  bluetooth.println("Commands: ON, OFF, AUTO, MANUAL, STATUS");
}

void loop() {
  // Read Bluetooth commands
  if (bluetooth.available()) {
    String command = bluetooth.readStringUntil('\n');
    command.trim();
    command.toUpperCase();

    if (command == "ON") {
      autoMode = false;
      setPump(true);
      bluetooth.println("Pump ON - MANUAL");
    }
    else if (command == "OFF") {
      autoMode = false;
      setPump(false);
      bluetooth.println("Pump OFF - MANUAL");
    }
    else if (command == "AUTO") {
      autoMode = true;
      bluetooth.println("Automatic mode enabled");
    }
    else if (command == "MANUAL") {
      autoMode = false;
      bluetooth.println("Manual mode enabled");
    }
    else if (command == "STATUS") {
      sendStatus(readMoisture());
    }
  }

  // Update sensor and display every second
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();

    int moisture = readMoisture();

    if (autoMode) {
      if (moisture < MOISTURE_THRESHOLD) {
        setPump(true);
      } else {
        setPump(false);
      }
    }

    showStatus(moisture);
    sendStatus(moisture);

    Serial.print("Raw sensor: ");
    Serial.print(analogRead(moisturePin));
    Serial.print(" | Moisture: ");
    Serial.print(moisture);
    Serial.print("% | Pump: ");
    Serial.println(pumpOn ? "ON" : "OFF");
  }
}
