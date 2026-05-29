#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_MOSI 23
#define TFT_SCK 18
#define TFT_CS 5
#define TFT_DC 2
#define TFT_RST 4

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

static const char *names[] = {"Revano", "Ucup", "Hanif"};
static const size_t nameCount = sizeof(names) / sizeof(names[0]);
static size_t activeNameIndex = 0;
static unsigned long lastUpdate = 0;
static const unsigned long updateIntervalMs = 3000;
static const int nameTextY = 78;
static const int nameTextHeight = 32;

static void drawStaticScreen()
{
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextWrap(false);

    tft.setTextSize(2);
    tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);

    int16_t x1 = 0;
    int16_t y1 = 0;
    uint16_t w = 0;
    uint16_t h = 0;
    const char *title = "MONITORING SISTEM";
    tft.getTextBounds(title, 0, 0, &x1, &y1, &w, &h);
    tft.setCursor((tft.width() - w) / 2, 14);
    tft.print(title);
}

static void drawName(const char *name)
{
    char temperatureBuffer[24];
    snprintf(temperatureBuffer, sizeof(temperatureBuffer), "%s", name);

    tft.fillRect(0, nameTextY, tft.width(), nameTextHeight, ST77XX_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);

    int16_t x1 = 0;
    int16_t y1 = 0;
    uint16_t w = 0;
    uint16_t h = 0;
    tft.getTextBounds(temperatureBuffer, 0, 0, &x1, &y1, &w, &h);
    tft.setCursor((tft.width() - w) / 2, nameTextY + 6);
    tft.print(temperatureBuffer);
}

void setup()
{
    Serial.begin(115200);

    SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);
    tft.initR(INITR_BLACKTAB);
    tft.setRotation(1);

    drawStaticScreen();
    drawName(names[activeNameIndex]);
    lastUpdate = millis();
}

void loop()
{
    if (millis() - lastUpdate >= updateIntervalMs) {
        lastUpdate = millis();

        activeNameIndex = (activeNameIndex + 1) % nameCount;
        drawName(names[activeNameIndex]);
    }

    delay(10);
}
