# Smart Modbus Soil Logger

An embedded systems project designed to query a 4-in-1 agricultural soil sensor (Moisture, Temperature, Electrical Conductivity, and pH) via the Modbus RTU protocol over RS485. The system displays real-time metrics on an OLED screen and continuously logs timestamped data to an SD card for further analysis.

## Features
* **Modbus RTU Communication**: Queries an industrial NPK/Soil sensor using a hardware serial interface.
* **Hexadecimal Data Parsing**: Handles raw byte arrays, utilizing bit-shifting to calculate sensor values from high and low data registers.
* **Real-Time UI**: Displays parsed environmental data continuously on an SSD1306 OLED.
* **Non-Volatile Logging**: Appends data to a CSV file (`log_data.csv`) on a MicroSD card.
* **RTC Integration**: Provides accurate time-stamping using a PCF8563 Real-Time Clock module.
* **Fault Tolerance**: Includes on-screen error handling if the SD card fails to write or if the Modbus query times out.

## Hardware Components
* **Microcontroller**: Any board with 3.3V logic and a hardware serial port (e.g., ESP32, Seeed XIAO, Arduino Due),I used seediuno xiao and it's expansion board for this.
* **Soil Sensor**: RS485 Modbus 4-in-1 Soil Sensor (Moisture, Temp, EC, pH).
* **RS485 to TTL Converter**: MAX485 or similar module to interface the sensor with the microcontroller's UART.
* **Display**: 0.96" SSD1306 I2C OLED.
* **RTC Module**: PCF8563 (I2C).
* **Storage**: MicroSD Card Module (SPI).

## Pin Configuration (General Guide)
| Component | Pin Function | MCU Pin Example (Check your specific board) |
| :--- | :--- | :--- |
| **RS485 Module** | RX / TX | Hardware `Serial1` (e.g., Pins 6 & 7) |
| **OLED & RTC** | SDA / SCL | Default Hardware I2C Pins |
| **SD Module** | MOSI/MISO/SCK | Default Hardware SPI Pins |
| **SD Module** | CS (Chip Select)| Pin 2 (Configurable in code) |

## Dependencies 
To compile this project, install the following libraries via the Arduino Library Manager:
* `RTClib` by Adafruit
* `Adafruit GFX Library`
* `Adafruit SSD1306`
* Standard core libraries: `SPI.h`, `Wire.h`, `SD.h`

## How It Works
1. **Initialization**: The system attempts to initialize the OLED, RTC, and SD card. If the SD card initializes successfully, it generates a CSV header if the file does not already exist.
2. **Modbus Query**: The MCU sends an 8-byte hexadecimal request frame (`0x01, 0x03, 0x00, 0x00, 0x00, 0x04, 0x44, 0x09`) to read 4 holding registers starting at address `0x00`.
3. **Parsing**: The 13-byte response is captured. The high and low bytes for each parameter are merged using bitwise operations (`(response[X] << 8) | response[Y]`).
4. **Output**: The parsed floats are rendered to the OLED and concatenated into a CSV string with the current RTC timestamp before being written to the SD card. 

## Data Output Format (`log_data.csv`)
```csv
DateTime,Moisture(%),Temp(C),EC(us/cm),pH
15-04-2026 14:30:00,45.2,24.5,120,6.5
15-04-2026 14:30:03,45.2,24.5,120,6.5
