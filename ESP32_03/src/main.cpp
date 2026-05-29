#include <Arduino.h>
#include <math.h>
#include <max6675.h>

// VSPI pins on ESP32
static const int MAX6675_SCK_PIN = 18;
static const int MAX6675_SO_PIN = 19;
static const int MAX6675_CS_PIN = 12;

MAX6675 thermocouple(MAX6675_SCK_PIN, MAX6675_CS_PIN, MAX6675_SO_PIN);

void setup()
{
    Serial.begin(115200);
    delay(500);

    Serial.println("MAX6675 + ESP32");
    Serial.println("Pin config: SCK=18, SO/MISO=19, CS=12, MOSI=not used");

    // MAX6675 needs a short startup time before first valid conversion.
    delay(250);
}

void loop()
{
    const float temperatureC = thermocouple.readCelsius();

    // Open-circuit thermocouple (or sensor read failure) is returned as NaN.
    if (isnan(temperatureC)) {
        Serial.println("ERROR: Sensor MAX6675 tidak terhubung / termokopel open-circuit.");
    } else {
        Serial.print("Suhu: ");
        Serial.print(temperatureC, 2);
        Serial.println(" C");
    }

    delay(250);
}
