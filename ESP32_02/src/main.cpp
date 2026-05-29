#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

static const int SD_CS_PIN = 14;
static const int SD_MOSI_PIN = 23;
static const int SD_MISO_PIN = 19;
static const int SD_SCK_PIN = 18;

static const char *FILE_NAME = "/datalog.csv";
static SPIClass vspi(VSPI);

static void ensureLogFileExists()
{
    if (SD.exists(FILE_NAME)) {
        return;
    }

    File file = SD.open(FILE_NAME, FILE_WRITE);
    if (!file) {
        Serial.println("Gagal membuat file datalog.csv");
        return;
    }

    file.println("timestamp_ms,sensor_value");
    file.close();
    Serial.println("File datalog.csv berhasil dibuat");
}

static void readWholeFile()
{
    File file = SD.open(FILE_NAME, FILE_READ);
    if (!file) {
        Serial.println("Tidak bisa membuka datalog.csv untuk dibaca");
        return;
    }

    Serial.println("=== Isi datalog.csv ===");
    while (file.available()) {
        Serial.write(file.read());
    }
    Serial.println();
    Serial.println("=== Selesai membaca file ===");
    file.close();
}

static void writeLogData()
{
    const unsigned long timestampMs = millis();
    const float sensorValue = 20.0f + (float)random(0, 1000) / 10.0f;

    File file = SD.open(FILE_NAME, FILE_WRITE);
    if (!file) {
        Serial.println("Gagal membuka file untuk menulis");
        return;
    }

    file.print(timestampMs);
    file.print(',');
    file.println(sensorValue, 2);
    file.close();

    Serial.print("Tulis data: ");
    Serial.print(timestampMs);
    Serial.print(", ");
    Serial.println(sensorValue, 2);
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("=== ESP32 MicroSD Logger ===");

    randomSeed(micros());

    vspi.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
    if (!SD.begin(SD_CS_PIN, vspi)) {
        Serial.println("Inisialisasi MicroSD gagal");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("MicroSD siap digunakan");
    ensureLogFileExists();
    readWholeFile();
}

void loop()
{
    static unsigned long lastWriteMs = 0;

    if (millis() - lastWriteMs >= 1000) {
        lastWriteMs = millis();
        writeLogData();
    }
}
