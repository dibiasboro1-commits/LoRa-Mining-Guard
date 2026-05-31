#include <SPI.h>
#include "../include/config.h"
#include <LoRa.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialize LCD (4x4 character LCD - 16x2 display)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Buzzer connected to pin 3
const int buzzerPin = 3;

// Variables to store received data
float receivedGas = 0;
float receivedTemp = 0;
float receivedHumidity = 0;

// Timeout tracking
unsigned long lastPacketReceived = 0;
const unsigned long timeoutPeriod = 5000;  // 5 seconds

void setup() {
  Serial.begin(115200);
  lcd.begin();
  lcd.backlight();

  // Initialize LoRa receiver
  LoRa.begin(LORA_FREQUENCY);
  while (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println(F("LoRa initialization failed!"));
    delay(1000);
  }

  lcd.setCursor(0, 0);
  lcd.print(F("Mining Guard Ready"));
  delay(2000);
  lcd.clear();
}

void loop() {
  // Check for incoming LoRa packets
  receiveLoRaData();

  // Check communication timeout
  checkTimeout();

  // Check thresholds and trigger buzzer
  checkThresholds();

  delay(100);
}

// Receive and parse LoRa data
void receiveLoRaData() {
  String receivedData = "";

  // Parse packet if received
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    lastPacketReceived = millis();

    // Read packet
    while (LoRa.available()) {
      receivedData += (char)LoRa.read();
    }

    Serial.print(F("Received packet: "));
    Serial.println(receivedData);

    // Parse data format: gas|humidity|temp
    int firstIndex = receivedData.indexOf('|');
    int secondIndex = receivedData.indexOf('|', firstIndex + 1);

    if (firstIndex > 0 && secondIndex > 0) {
      String gasStr = receivedData.substring(0, firstIndex);
      String humidityStr = receivedData.substring(firstIndex + 1, secondIndex);
      String tempStr = receivedData.substring(secondIndex + 1);

      // Convert to float values
      receivedGas = gasStr.toFloat();
      receivedHumidity = humidityStr.toFloat();
      receivedTemp = tempStr.toFloat();

      // Display on LCD
      displayData();
    } else {
      Serial.println(F("Invalid data format received"));
    }
  }
}

// Display received data on LCD
void displayData() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Gas: "));
  lcd.print(receivedGas, 0);
  lcd.print(F(" ppm"));

  lcd.setCursor(0, 1);
  lcd.print(F("T: "));
  lcd.print(receivedTemp, 1);
  lcd.print(F("C H: "));
  lcd.print(receivedHumidity, 1);
  lcd.print(F("%%"));
}

// Check if communication timeout occurred
void checkTimeout() {
  if (millis() - lastPacketReceived > timeoutPeriod) {
    lcd.setCursor(0, 2);
    lcd.print(F("NO SIGNAL      "));
    tone(buzzerPin, 2000, 500);
  }
}

// Check thresholds and trigger buzzer
void checkThresholds() {
  bool thresholdExceeded = false;

  if (receivedGas > GAS_THRESHOLD) {
    lcd.setCursor(0, 3);
    lcd.print(F("GAS ALERT!     "));
    thresholdExceeded = true;
  }

  if (receivedTemp > TEMP_THRESHOLD) {
    lcd.setCursor(0, 3);
    lcd.print(F("TEMP ALERT!    "));
    thresholdExceeded = true;
  }

  if (receivedHumidity > HUMIDITY_THRESHOLD) {
    lcd.setCursor(0, 3);
    lcd.print(F("HUMID ALERT!   "));
    thresholdExceeded = true;
  }

  // Trigger buzzer if any threshold exceeded
  if (thresholdExceeded) {
    tone(buzzerPin, 1000, 1000);
  } else {
    noTone(buzzerPin);
  }
}