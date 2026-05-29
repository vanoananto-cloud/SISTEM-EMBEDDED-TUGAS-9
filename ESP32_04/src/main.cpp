/*
 * ===========================================================================
 * ESP32 SPI MASTER -> STM32 SPI SLAVE
 * Protocol:
 *   - Every 500 ms the master sends 1 command byte: 0xAA
 *   - The master then clocks 2 response bytes from the slave
 *   - Total transaction length: 3 bytes under one CS assertion
 * Hardware (ESP32 VSPI / SPI3_HOST):
 *   - MOSI = GPIO23
 *   - MISO = GPIO19
 *   - SCK  = GPIO18
 *   - CS   = GPIO2
 * ===========================================================================
 */

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "Arduino.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "SPI_MASTER";

static constexpr gpio_num_t PIN_MOSI = GPIO_NUM_23;
static constexpr gpio_num_t PIN_MISO = GPIO_NUM_19;
static constexpr gpio_num_t PIN_SCK = GPIO_NUM_18;
static constexpr gpio_num_t PIN_CS = GPIO_NUM_2;

static constexpr spi_host_device_t SPI_HOST_USED = SPI3_HOST;
static constexpr uint32_t SPI_CLOCK_HZ = 1 * 1000 * 1000;
static constexpr uint8_t SPI_CMD_READ_SENSOR = 0xAA;
static constexpr TickType_t POLL_PERIOD_MS = 500;

static spi_device_handle_t sSpiDevice = nullptr;

static void spi_master_init(void)
{
    spi_bus_config_t bus_cfg = {};
    bus_cfg.mosi_io_num = PIN_MOSI;
    bus_cfg.miso_io_num = PIN_MISO;
    bus_cfg.sclk_io_num = PIN_SCK;
    bus_cfg.quadwp_io_num = -1;
    bus_cfg.quadhd_io_num = -1;
    bus_cfg.max_transfer_sz = 8;

    ESP_ERROR_CHECK(spi_bus_initialize(SPI_HOST_USED, &bus_cfg, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t dev_cfg = {};
    dev_cfg.clock_speed_hz = SPI_CLOCK_HZ;
    dev_cfg.mode = 0;
    dev_cfg.spics_io_num = PIN_CS;
    dev_cfg.queue_size = 1;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI_HOST_USED, &dev_cfg, &sSpiDevice));

    ESP_LOGI(TAG, "SPI initialized: MOSI=%d MISO=%d SCK=%d CS=%d, clock=%lu Hz",
             (int)PIN_MOSI, (int)PIN_MISO, (int)PIN_SCK, (int)PIN_CS,
             (unsigned long)SPI_CLOCK_HZ);
}

static esp_err_t spi_master_request_sensor(uint8_t *resp_hi, uint8_t *resp_lo)
{
    uint8_t tx_data[3] = {SPI_CMD_READ_SENSOR, 0x00, 0x00};
    uint8_t rx_data[3] = {0};

    spi_transaction_t trans = {};
    trans.length = 24;
    trans.rxlength = 24;
    trans.tx_buffer = tx_data;
    trans.rx_buffer = rx_data;

    esp_err_t ret = spi_device_transmit(sSpiDevice, &trans);
    if (ret != ESP_OK) {
        return ret;
    }

    if (resp_hi != nullptr) {
        *resp_hi = rx_data[1];
    }
    if (resp_lo != nullptr) {
        *resp_lo = rx_data[2];
    }

    return ESP_OK;
}

static void spi_poll_task(void *pvParameters)
{
    (void)pvParameters;

    while (true) {
        uint8_t sensor_hi = 0;
        uint8_t sensor_lo = 0;
        esp_err_t ret = spi_master_request_sensor(&sensor_hi, &sensor_lo);

        if (ret == ESP_OK) {
            uint16_t sensor_value = (static_cast<uint16_t>(sensor_hi) << 8) |
                                    static_cast<uint16_t>(sensor_lo);
            ESP_LOGI(TAG, "CMD 0x%02X -> sensor raw 0x%04X (%u)",
                     SPI_CMD_READ_SENSOR,
                     sensor_value,
                     sensor_value);
        } else {
            ESP_LOGE(TAG, "SPI transaction failed: %s", esp_err_to_name(ret));
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
    }
}

void setup()
{
    spi_master_init();

    xTaskCreate(spi_poll_task, "spi_poll_task", 4096, nullptr, 5, nullptr);

    ESP_LOGI(TAG, "Master ready. Sending 0xAA every %u ms.",
             (unsigned)POLL_PERIOD_MS);
}

void loop()
{
    vTaskDelay(pdMS_TO_TICKS(1000));
}
