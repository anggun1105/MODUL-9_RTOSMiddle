// ======================================================
// ESP32 FreeRTOS + DHT22 + LCD I2C + SD Card CSV
// Framework Arduino - PlatformIO
// ======================================================

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

// ======================================================
// CONFIGURATION
// ======================================================

// ----------------------
// DHT22
// ----------------------

#define DHTPIN 4
#define DHTTYPE DHT22

// ----------------------
// LCD I2C
// ----------------------

#define LCD_ADDRESS 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS    2

#define I2C_SDA 21
#define I2C_SCL 22

// ----------------------
// SD CARD SPI
// ----------------------

#define SD_MISO 19
#define SD_MOSI 23
#define SD_SCK  18
#define SD_CS   5

// ======================================================
// TASK DELAY
// ======================================================

#define SENSOR_DELAY   2000 / portTICK_PERIOD_MS
#define SD_DELAY       3000 / portTICK_PERIOD_MS
#define LCD_DELAY      1000 / portTICK_PERIOD_MS
#define READCSV_DELAY  5000 / portTICK_PERIOD_MS

// ======================================================
// GLOBAL VARIABLE
// ======================================================

float temperature = 0;
float humidity = 0;

// ======================================================
// OBJECT
// ======================================================

DHT dht(DHTPIN, DHTTYPE);

LiquidCrystal_I2C lcd(
    LCD_ADDRESS,
    LCD_COLUMNS,
    LCD_ROWS
);

// ======================================================
// TASK HANDLE
// ======================================================

TaskHandle_t sensorTaskHandle;
TaskHandle_t sdTaskHandle;
TaskHandle_t lcdTaskHandle;
TaskHandle_t readCSVTaskHandle;

// ======================================================
// INITIALIZE SD CARD
// ======================================================

void initSDCard() {

    Serial.println("Initializing SD Card...");

    SPI.begin(
        SD_SCK,
        SD_MISO,
        SD_MOSI,
        SD_CS
    );

    if (!SD.begin(SD_CS)) {

        Serial.println("SD Card Mount Failed!");

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("SD Failed");

        return;
    }

    uint8_t cardType = SD.cardType();

    if (cardType == CARD_NONE) {

        Serial.println("No SD Card Attached!");

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("No SD Card");

        return;
    }

    Serial.println("SD Card Ready");

    uint64_t cardSize =
        SD.cardSize() / (1024 * 1024);

    Serial.print("SD Size: ");
    Serial.print(cardSize);
    Serial.println(" MB");

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SD Ready");
}

// ======================================================
// TASK 1
// READ DHT22 SENSOR
// PRIORITY = 2
// ======================================================

void taskReadDHT22(void *pvParameters) {

    while (1) {

        humidity = dht.readHumidity();

        temperature = dht.readTemperature();

        if (!isnan(humidity) &&
            !isnan(temperature)) {

            Serial.println();

            Serial.print("Temperature : ");
            Serial.print(temperature);
            Serial.println(" C");

            Serial.print("Humidity    : ");
            Serial.print(humidity);
            Serial.println(" %");

        } else {

            Serial.println("Failed to read DHT22");
        }

        vTaskDelay(SENSOR_DELAY);
    }
}

// ======================================================
// TASK 2
// WRITE CSV TO SD CARD
// PRIORITY = 2
// ======================================================

void taskWriteCSV(void *pvParameters) {

    while (1) {

        File file =
            SD.open("/data.csv", FILE_WRITE);

        if (!file) {

            Serial.println(
                "Failed to open data.csv"
            );

        } else {

            // Header CSV
            if (file.size() == 0) {

                file.println(
                    "Temperature,Humidity"
                );
            }

            // Write sensor data
            file.print(temperature);
            file.print(",");
            file.println(humidity);

            file.flush();

            file.close();

            Serial.println(
                "Data saved to CSV"
            );
        }

        vTaskDelay(SD_DELAY);
    }
}

// ======================================================
// TASK 3
// DISPLAY LCD I2C
// PRIORITY = 3
// ======================================================

void taskLCD(void *pvParameters) {

    while (1) {

        lcd.clear();

        lcd.setCursor(0, 0);

        lcd.print("Temp:");
        lcd.print(temperature);
        lcd.print(" C");

        lcd.setCursor(0, 1);

        lcd.print("Hum :");
        lcd.print(humidity);
        lcd.print("%");

        vTaskDelay(LCD_DELAY);
    }
}

// ======================================================
// TASK 4
// READ CSV FILE
// PRIORITY = 1
// ======================================================

void taskReadCSV(void *pvParameters) {

    while (1) {

        Serial.println();
        Serial.println(
            "===== READ CSV ====="
        );

        File file = SD.open("/data.csv");

        if (!file) {

            Serial.println(
                "Failed to open CSV"
            );

        } else {

            while (file.available()) {

                Serial.write(file.read());
            }

            file.close();

            Serial.println();
            Serial.println(
                "===================="
            );
        }

        vTaskDelay(READCSV_DELAY);
    }
}

// ======================================================
// SETUP
// ======================================================

void setup() {

    // ----------------------
    // SERIAL
    // ----------------------

    Serial.begin(115200);

    Serial.println();
    Serial.println(
        "ESP32 RTOS Started"
    );

    // ----------------------
    // DHT22
    // ----------------------

    dht.begin();

    // ----------------------
    // LCD I2C
    // ----------------------

    Wire.begin(I2C_SDA, I2C_SCL);

    lcd.init();
    lcd.backlight();
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("System Start");

    delay(2000);

    // ----------------------
    // SD CARD
    // ----------------------

    initSDCard();

    delay(1000);

    // ==================================================
    // CREATE TASK
    // ==================================================

    xTaskCreate(
        taskReadDHT22,
        "DHT22_Task",
        4096,
        NULL,
        2,
        &sensorTaskHandle
    );

    xTaskCreate(
        taskWriteCSV,
        "SD_Task",
        4096,
        NULL,
        2,
        &sdTaskHandle
    );

    xTaskCreate(
        taskLCD,
        "LCD_Task",
        4096,
        NULL,
        3,
        &lcdTaskHandle
    );

    xTaskCreate(
        taskReadCSV,
        "ReadCSV_Task",
        4096,
        NULL,
        1,
        &readCSVTaskHandle
    );

    Serial.println();
    Serial.println(
        "All tasks created"
    );
}

// ======================================================
// LOOP
// ======================================================

void loop() {

    // kosong
}