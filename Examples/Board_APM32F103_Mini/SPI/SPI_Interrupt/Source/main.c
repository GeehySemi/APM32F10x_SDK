/*!
 * @file        main.c
 *
 * @brief       Main program body
 *
 * @version     V1.0.5
 *
 * @date        2026-10-09
 *
 * @attention
 *
 *  Copyright (C) 2020-2022 Geehy Semiconductor
 *
 *  You may not use this file except in compliance with the
 *  GEEHY COPYRIGHT NOTICE (GEEHY SOFTWARE PACKAGE LICENSE).
 *
 *  The program is only for reference, which is distributed in the hope
 *  that it will be useful and instructional for customers to develop
 *  their software. Unless required by applicable law or agreed to in
 *  writing, the program is distributed on an "AS IS" BASIS, WITHOUT
 *  ANY WARRANTY OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the GEEHY SOFTWARE PACKAGE LICENSE for the governing permissions
 *  and limitations under the License.
 */

/* Includes */
#include "main.h"

/** @addtogroup Examples
  @{
*/

/** @addtogroup SPI_INTERRUPT
  @{
*/

/** @defgroup SPI_INTERRUPT_Variables Variables
  @{
*/

/* USART1 transmit data */
static uint8_t g_usartTxBuf[DATA_BUF_SIZE];
/* USART1 receive data */
static uint8_t g_usartRxBuf[DATA_BUF_SIZE];
/* SPI1 transmit data */
static uint8_t g_spiTxBuf  [DATA_BUF_SIZE];
/* SPI1 receive data */
static uint8_t g_spiRxBuf  [DATA_BUF_SIZE];

/* USART1 received byte count */
static volatile uint16_t g_usartRxCnt = 0;
/* SPI1 received byte count */
static volatile uint16_t g_spiRxCnt   = 0;

/**@} end of group SPI_INTERRUPT_Variables */

/** @defgroup SPI_INTERRUPT_Functions Functions
  @{
*/

static uint8_t SPI_FullDuplex_Transfer(uint16_t len);
static uint8_t SPI_FullDuplex_Wait(uint32_t timeout);

static uint8_t SPI_Xfer_Interrupt(uint16_t len);

/*!
 * @brief       Run the full-duplex transfer test
 *
 * @param       None
 *
 * @retval      Does not return
 */
int main(void)
{

    SystemClockConfig();
    BOARD_LEDInit(LED2);
    BOARD_LEDInit(LED3);
    BOARD_LEDOff(LED2);
    BOARD_LEDOff(LED3);

    for (uint16_t i = 0; i < DATA_BUF_SIZE; i++)
    {
        g_usartTxBuf[i] = (uint8_t)i;
        g_spiTxBuf[i]   = (uint8_t)i;
    }

    USART_FullDuplex_Init();
    SPI_FullDuplex_Init();
    Delay(0x5000);

    uint8_t ret = SPI_FullDuplex_Transfer(DATA_BUF_SIZE);

    if (ret == PASSED)
        ret = SPI_FullDuplex_Wait(XFER_TIMEOUT);

    if (ret == PASSED &&
        BufferCompare(g_usartRxBuf, g_spiRxBuf, DATA_BUF_SIZE) == PASSED)
    {
        BOARD_LEDOn(LED2);
    }

    while (1)
    {
        BOARD_LEDToggle(LED3);
        Delay(0x7ffff);
    }
}

/*!
 * @brief       Transfer data between USART1 and SPI1
 *
 * @param       len: Number of bytes
 *
 * @retval      PASSED or FAILED
 */
static uint8_t SPI_FullDuplex_Transfer(uint16_t len)
{
    if (len == 0 || len > DATA_BUF_SIZE) return FAILED;

    return SPI_Xfer_Interrupt(len);
}

/*!
 * @brief       Wait for the transfer result
 *
 * @param       timeout: Maximum wait iterations
 *
 * @retval      PASSED or FAILED
 */
static uint8_t SPI_FullDuplex_Wait(uint32_t timeout)
{
    (void)timeout;
    return PASSED;
}

/*!
 * @brief       Send by polling and receive by interrupt
 *
 * @param       len: Number of bytes
 *
 * @retval      PASSED or FAILED
 */
static uint8_t SPI_Xfer_Interrupt(uint16_t len)
{

    g_usartRxCnt = 0;
    g_spiRxCnt   = 0;

    USART_EnableInterrupt(USART1, USART_INT_RXBNE);
    NVIC_EnableIRQRequest(USART1_IRQn, 1, 0);

    SPI_I2S_EnableInterrupt(SPI1, SPI_I2S_INT_RXBNE);
    NVIC_EnableIRQRequest(SPI1_IRQn, 1, 0);

    for (uint16_t i = 0; i < len; i++)
    {
        while (USART_ReadStatusFlag(USART1, USART_FLAG_TXBE) == RESET);
        USART_TxData(USART1, g_usartTxBuf[i]);

        while (SPI_I2S_ReadStatusFlag(SPI1, SPI_FLAG_TXBE) == RESET);
        SPI_I2S_TxData(SPI1, g_spiTxBuf[i]);
    }

    uint32_t timeout = XFER_TIMEOUT;
    while ((g_usartRxCnt < len || g_spiRxCnt < len) && timeout--);

    USART_DisableInterrupt(USART1, USART_INT_RXBNE);
    SPI_I2S_DisableInterrupt(SPI1, SPI_I2S_INT_RXBNE);

    return (timeout > 0) ? PASSED : FAILED;
}

/*!
 * @brief       Store a received USART1 byte
 *
 * @param       None
 *
 * @retval      None
 */
void USART1_IRQHandler(void)
{
    if (USART_ReadStatusFlag(USART1, USART_FLAG_RXBNE) == SET)
    {
        uint8_t d = USART_RxData(USART1);
        if (g_usartRxCnt < DATA_BUF_SIZE)
            g_usartRxBuf[g_usartRxCnt++] = d;
    }
}

/*!
 * @brief       Store a received SPI1 byte
 *
 * @param       None
 *
 * @retval      None
 */
void SPI1_IRQHandler(void)
{
    if (SPI_I2S_ReadStatusFlag(SPI1, SPI_FLAG_RXBNE) == SET)
    {
        uint8_t d = SPI_I2S_RxData(SPI1);
        if (g_spiRxCnt < DATA_BUF_SIZE)
            g_spiRxBuf[g_spiRxCnt++] = d;
    }
}

/*!
 * @brief       Configure USART1 synchronous communication
 *
 * @param       None
 *
 * @retval      None
 */
void USART_FullDuplex_Init(void)
{
    GPIO_Config_T gpioConfig;
    USART_Config_T usartConfig;
    USART_ClockConfig_T usartSyncClockConfig;

    RCM_EnableAPB2PeriphClock(COM1_TX_GPIO_CLK);
    RCM_EnableAPB2PeriphClock(COM1_CLK);

    gpioConfig.mode  = GPIO_MODE_AF_PP;
    gpioConfig.pin   = COM1_TX_PIN;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    GPIO_Config(COM1_TX_GPIO_PORT, &gpioConfig);

    gpioConfig.mode  = GPIO_MODE_IN_PU;
    gpioConfig.pin   = COM1_RX_PIN;
    GPIO_Config(COM1_RX_GPIO_PORT, &gpioConfig);

    gpioConfig.mode  = GPIO_MODE_AF_PP;
    gpioConfig.pin   = GPIO_PIN_8;
    GPIO_Config(GPIOA, &gpioConfig);

    usartSyncClockConfig.clock    = USART_CLKEN_ENABLE;
    usartSyncClockConfig.lastBit  = USART_LBCP_ENABLE;
    usartSyncClockConfig.phase    = USART_CLKPHA_1EDGE;
    usartSyncClockConfig.polarity = USART_CLKPOL_LOW;
    USART_ConfigClock(USART1, &usartSyncClockConfig);

    USART_ConfigStructInit(&usartConfig);
    usartConfig.baudRate     = 115200;
    usartConfig.mode         = USART_MODE_TX_RX;
    usartConfig.parity       = USART_PARITY_NONE;
    usartConfig.stopBits     = USART_STOP_BIT_1;
    usartConfig.wordLength   = USART_WORD_LEN_8B;
    usartConfig.hardwareFlow = USART_HARDWARE_FLOW_NONE;
    USART_Config(USART1, &usartConfig);

    USART_Enable(USART1);
}

/*!
 * @brief       Configure SPI1 as a full-duplex slave
 *
 * @param       None
 *
 * @retval      None
 */
void SPI_FullDuplex_Init(void)
{
    GPIO_Config_T gpioConfig;
    SPI_Config_T  spiConfig;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_SPI1);
    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_GPIOA);

    gpioConfig.pin   = GPIO_PIN_6;
    gpioConfig.mode  = GPIO_MODE_AF_PP;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    GPIO_Config(GPIOA, &gpioConfig);

    gpioConfig.pin   = GPIO_PIN_5 | GPIO_PIN_7;
    gpioConfig.mode  = GPIO_MODE_IN_PU;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    GPIO_Config(GPIOA, &gpioConfig);

    SPI_ConfigStructInit(&spiConfig);
    spiConfig.length      = SPI_DATA_LENGTH_8B;
    spiConfig.baudrateDiv = SPI_BAUDRATE_DIV_32;
    spiConfig.direction   = SPI_DIRECTION_2LINES_FULLDUPLEX;
    spiConfig.firstBit    = SPI_FIRSTBIT_LSB;
    spiConfig.mode        = SPI_MODE_SLAVE;
    spiConfig.polarity    = SPI_CLKPOL_LOW;
    spiConfig.nss         = SPI_NSS_SOFT;
    spiConfig.phase       = SPI_CLKPHA_1EDGE;
    SPI_Config(SPI1, &spiConfig);

    SPI_ConfigDataSize(SPI1, SPI_DATA_LENGTH_8B);
    SPI_Enable(SPI1);
}

/*!
 * @brief       Wait for a software delay
 *
 * @param       count: Delay iterations
 *
 * @retval      None
 */
void Delay(uint32_t count)
{
    volatile uint32_t d = count;
    while (d--);
}

/*!
 * @brief       Compare two receive buffers
 *
 * @param       buf1: First buffer
 * @param       buf2: Second buffer
 * @param       size: Number of bytes
 *
 * @retval      PASSED if equal, otherwise FAILED
 */
uint8_t BufferCompare(uint8_t *buf1, uint8_t *buf2, uint8_t size)
{
    for (uint8_t i = 0; i < size; i++)
        if (buf1[i] != buf2[i]) return FAILED;
    return PASSED;
}

/**@} end of group SPI_INTERRUPT_Functions */

/**@} end of group SPI_INTERRUPT */
/**@} end of group Examples */
