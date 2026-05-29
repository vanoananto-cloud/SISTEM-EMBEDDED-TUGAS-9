/*
 * STM32 SPI SLAVE example for paired communication with ESP32 master
 * Protocol:
 *   - ESP32 sends 0xAA as the request byte
 *   - STM32 returns 2 bytes of sensor data in the same CS frame
 *
 * Notes:
 *   - Configure SPI in slave mode, mode 0 (CPOL=0, CPHA=0)
 *   - Use EXTI on CS pin for frame synchronization
 *   - Replace SENSOR_ReadRaw16() with your real sensor read function
 */

#include "main.h"
#include "stm32f1xx_hal.h"

extern SPI_HandleTypeDef hspi1;

#define SPI_FRAME_LEN      3u
#define SPI_CMD_READ       0xAAu

static uint8_t spi_tx_buf[SPI_FRAME_LEN] = {0x00u, 0x12u, 0x34u};
static uint8_t spi_rx_buf[SPI_FRAME_LEN] = {0u};
static volatile uint8_t spi_frame_active = 0u;

static uint16_t SENSOR_ReadRaw16(void)
{
    /* Replace with real sensor acquisition */
    return 0x1234u;
}

static void SPI_PrepareResponse(void)
{
    uint16_t sensor = SENSOR_ReadRaw16();
    spi_tx_buf[0] = 0x00u;
    spi_tx_buf[1] = (uint8_t)(sensor >> 8);
    spi_tx_buf[2] = (uint8_t)(sensor & 0xFFu);
}

static void SPI_ArmTransfer(void)
{
    spi_frame_active = 1u;
    SPI_PrepareResponse();

    /* Start one 3-byte full-duplex transfer for the whole CS frame */
    HAL_SPI_TransmitReceive_IT(&hspi1, spi_tx_buf, spi_rx_buf, SPI_FRAME_LEN);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == SPI_CS_Pin)
    {
        if (HAL_GPIO_ReadPin(SPI_CS_GPIO_Port, SPI_CS_Pin) == GPIO_PIN_RESET)
        {
            /* CS falling edge: start of frame */
            SPI_ArmTransfer();
        }
        else
        {
            /* CS rising edge: end of frame */
            spi_frame_active = 0u;
            HAL_SPI_Abort_IT(&hspi1);
        }
    }
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance != SPI1)
    {
        return;
    }

    if (spi_frame_active && spi_rx_buf[0] == SPI_CMD_READ)
    {
        /* Command accepted; response was already shifted out by the transfer */
    }
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance != SPI1)
    {
        return;
    }

    /* Transfer complete. Keep buffer ready for next CS frame. */
    spi_frame_active = 0u;
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance != SPI1)
    {
        return;
    }

    spi_frame_active = 0u;
    HAL_SPI_Abort_IT(&hspi1);
}

void SPI_Slave_Init(void)
{
    /* Call this after MX_SPI1_Init() and GPIO/EXTI initialization */
    SPI_PrepareResponse();
}

/*
 * Recommended STM32 CS sync structure:
 * 1. EXTI falling edge on CS -> clear indexes, load tx buffer, enable SPI IT
 * 2. Receive command byte 0xAA from ESP32
 * 3. Shift out 2 sensor bytes while CS stays low
 * 4. EXTI rising edge on CS -> mark frame complete and reset state
 */
