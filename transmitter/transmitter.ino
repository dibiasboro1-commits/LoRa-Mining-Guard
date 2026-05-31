#include <SPI.h>
#include "../include/config.h"
#include <LoRa.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// DHT Sensor
const int dhtPin = 2;
const int dhtType = DHT22;

// Initialize DHT reader
DHT dht(dhtPin, dhtType);

// Initialize LCD (4x4 character LCD - 16x2 display)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Gas sensor variables
const int gasSensorPin = A0;
float gasValue = 0;

// Buzzer connected to pin 3
const int buzzerPin = 3;

void setup() {
  Serial.begin(115200);
  lcd.begin();
  lcd.backlight();

  // Initialize LoRa
  LoRa.begin(LORA_FREQUENCY);
  while (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println(F("LoRa communication failed. Checking LoRa hardware..."));
    delay(1000);
  }
}

void loop() {
  // Read sensors and check thresholds
  readSensors();

  // Send data through LoRa
  sendLoRaData();

  // Check for threshold violations
  checkThresholds();

  delay(TRANSMISSION_INTERVAL);
}

// Read sensor values
void readSensors() {
  // Read gas sensor
  gasValue = analogRead(gasSensorPin);

  // Read DHT sensors
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // Handle sensor failures
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println(F("DHT sensor failed to read"));
    return;
  }

  // Display values on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Gas: ", gasValue));
  lcd.setCursor(0, 1);
  lcd.print(F("Temp: ", temperature, 1));
  lcd.print(F(" °C   "));
  lcd.setCursor(0, 2);
  lcd.print(F("Humidity: ", humidity, 1));
  lcd.setCursor(0, 3);
  lcd.print(F("%%"));
}

// Send data through LoRa
void sendLoRaData() {
  String dataString = String(gasValue) + "|" +
                     String(dht.readHumidity(), 1) + "|" +
                     String(dht.readTemperature(), 1);

  LoRa.beginPacket();
  LoRa.write((uint8_t*) dataString.c_str());
  LoRa.endPacket();

  Serial.println(F("LoRa packet sent:"), dataString);
}

// Check thresholds and trigger buzzer if exceeded
void checkThresholds() {
  if (gasValue > GAS_THRESHOLD) {
    tone(buzzerPin, 1000, 50);
  }

  if (dht.readHumidity() > HUMIDITY_THRESHOLD) {
    tone(buzzerPin, 1000, 200);
  }

  if (dht.readTemperature() > TEMP_THRESHOLD) {
    tone(buzzerPin, 1000, 100);
  }

  // Handle timeout detection
  static unsigned long lastCommunication = 0;
  if (millis() - lastCommunication > 10000) {
    lcd.setCursor(0,3);
    lcd.print(F("NOLEAN moments");
    tone(buzzerPin, 2000, 200);
  }
}