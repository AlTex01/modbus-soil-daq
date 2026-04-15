#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <RTClib.h>              
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SENSOR_SERIAL Serial1      // Hardware Serial for RS485 (Pins 6 & 7)

// OLED Display Settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// RTC & SD Card Variables
RTC_PCF8563 rtc; 
const int chipSelect = 2;
File dataFile;
bool sdStatus = false;             // Tracks SD card initialization and write status

// ======================= SETUP =======================
void setup() {
  Serial.begin(115200);
  SENSOR_SERIAL.begin(9600);       // Modbus communication baud rate

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED allocation failed"));
    for(;;); // Halt if screen fails
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println(F("RTC not found"));
  }

  display.setCursor(0,0);
  display.println(F("SD Init..."));
  display.display();
  delay(1000);
  if (!SD.begin(chipSelect)) {
    Serial.println(F("SD card failed!"));
    sdStatus = false;
    display.println(F("SD Failed!"));
    display.display();
  } else {
    Serial.println(F("SD card initialized."));
    sdStatus = true;
    display.println(F("SD OK!"));     
    display.display();
    if (!SD.exists("log_data.csv")) {
      dataFile = SD.open("log_data.csv", FILE_WRITE);
      if (dataFile) {
        dataFile.println("DateTime,Moisture(%),Temp(C),EC(us/cm),pH");
        dataFile.close();
      }
    }
  }
  delay(2000); 
}


void loop() {
  
  // RS485 Soil Sensor (Modbus RTU)
  byte request[] = { 0x01, 0x03, 0x00, 0x00, 0x00, 0x04, 0x44, 0x09 };
  SENSOR_SERIAL.write(request, sizeof(request));
  SENSOR_SERIAL.flush();
  delay(200);

  byte response[13];
  int i = 0;
  unsigned long timeout = millis();

  while ((millis() - timeout) < 500 && i < 13) {
    if (SENSOR_SERIAL.available()) {
      response[i++] = SENSOR_SERIAL.read();
    }
  }

  float moisture = 0, soil_temp = 0, ec = 0, ph = 0;
  bool soil_valid = false;
  

  if (i >= 13 && response[0] == 0x01) {
    moisture  = (response[3] << 8) | response[4];
    soil_temp = (response[5] << 8) | response[6];
    ec        = (response[7] << 8) | response[8];
    ph        = (response[9] << 8) | response[10];
    soil_valid = true;
  }

  // --- 2. Display Data ---
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  if (soil_valid) {
    // Line 1: Moisture & Temperature
    display.setCursor(0, 0);
    display.print("Moist: ");
    display.print(moisture / 10.0, 1); display.print("%");
    
    display.setCursor(0, 16);
    display.print("Temp : "); display.print(soil_temp / 10.0, 1); display.print(" C");
    
    // Line 2: Electrical Conductivity & pH
    display.setCursor(0, 32);
    display.print("EC   : "); display.print(ec, 0); 
    
    display.setCursor(0, 48);
    display.print("pH   : "); display.print(ph / 10.0, 1);
  } else {
    display.setCursor(0, 0);
    display.println("Soil Sensor Error");
    display.println("Check RS485 wiring.");
  }

  display.setCursor(80, 0); 
  if (sdStatus) {
    display.print("Logging");
  } else {
    display.print("NO SD!");
  }

  display.display();

  // Log to SD Card 
  if (sdStatus) {
      DateTime now = rtc.now();
      char timeBuffer[25];
      
      // Format: DD-MM-YYYY HH:MM:SS
      sprintf(timeBuffer, "%02d-%02d-%04d %02d:%02d:%02d", 
              now.day(), now.month(), now.year(), 
              now.hour(), now.minute(), now.second());
              
      String dataString = String(timeBuffer);
    
      if (soil_valid) {
        dataString += "," + String(moisture / 10.0);
        dataString += "," + String(soil_temp / 10.0);
        dataString += "," + String(ec);
        dataString += "," + String(ph / 10.0);
      } else {
        dataString += ",ERR,ERR,ERR,ERR";
      }
    
      dataFile = SD.open("log_data.csv", FILE_WRITE);
      if (dataFile) {
        dataFile.println(dataString);
        dataFile.close();
        Serial.println(dataString); 
      } else {f
        sdStatus = false; 
      }
  }

  delay(3000); 
}
