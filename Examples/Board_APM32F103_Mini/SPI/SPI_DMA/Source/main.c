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

/** @addtogroup SPI_DMA
  @{
*/

/** @defgroup SPI_DMA_Variables Variables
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

/* Completed DMA receive channels */
static volatile uint8_t g_dmaRxCnt = 0;
/* DMA receive completion flag */
static volatile uint8_t g_dmaDone  = 0;

/**@} end of group SPI_DMA_Variables */

/** @defgroup SPI_DMA_Functions Functions
  @{
*/

static uint8_t SPI_FullDuplex_Transfer(uint16_t len);
static uint8_t SPI_FullDuplex_Wait(uint32_t timeout);

static uint8_t SPI_Xfer_Dma(uint16_t len);
static uint8_t SPI_Xfer_Wait(uint32_t timeout);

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

    return SPI_Xfer_Dma(len);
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
    return SPI_Xfer_Wait(timeout);
}

/*!
 * @brief       Disable DMA requests, channels and interrupts
 *
 * @param       None
 *
 * @retval      None
 */
static void SPI_DmaShutdown(void)
{

    USART_DisableDMA(USART1, USART_DMA_TX);
    USART_DisableDMA(USART1, USART_DMA_RX);
    SPI_I2S_DisableDMA(SPI1, SPI_I2S_DMA_REQ_TX);
    SPI_I2S_DisableDMA(SPI1, SPI_I2S_DMA_REQ_RX);

    DMA_Disable(DMA1_Channel4);
    DMA_Disable(DMA1_Channel5);
    DMA_Disable(DMA1_Channel3);
    DMA_Disable(DMA1_Channel2);

    DMA_DisableInterrupt(DMA1_Channel5, DMA_INT_TC);
    DMA_DisableInterrupt(DMA1_Channel2, DMA_INT_TC);
    NVIC_DisableIRQRequest(DMA1_Channel5_IRQn);
    NVIC_DisableIRQRequest(DMA1_Channel2_IRQn);
}

/*!
 * @brief       Start four DMA transfer channels
 *
 * @param       len: Number of bytes
 *
 * @retval      PASSED
 */
static uint8_t SPI_Xfer_Dma(uint16_t len)
{
    DMA_Config_T cfg;

    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);

    DMA_ConfigStructInit(&cfg);
    cfg.peripheralBaseAddr = (uint32_t)&USART1->DATA;
    cfg.memoryBaseAddr     = (uint32_t)g_usartTxBuf;
    cfg.dir                = DMA_DIR_PERIPHERAL_DST;
    cfg.bufferSize         = len;
    cfg.peripheralInc      = DMA_PERIPHERAL_INC_DISABLE;
    cfg.memoryInc          = DMA_MEMORY_INC_ENABLE;
    cfg.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    cfg.memoryDataSize     = DMA_MEMORY_DATA_SIZE_BYTE;
    cfg.loopMode           = DMA_MODE_NORMAL;
    cfg.priority           = DMA_PRIORITY_HIGH;
    DMA_Config(DMA1_Channel4, &cfg);

    DMA_ConfigStructInit(&cfg);
    cfg.peripheralBaseAddr = (uint32_t)&USART1->DATA;
    cfg.memoryBaseAddr     = (uint32_t)g_usartRxBuf;
    cfg.dir                = DMA_DIR_PERIPHERAL_SRC;
    cfg.bufferSize         = len;
    cfg.peripheralInc      = DMA_PERIPHERAL_INC_DISABLE;
    cfg.memoryInc          = DMA_MEMORY_INC_ENABLE;
    cfg.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    cfg.memoryDataSize     = DMA_MEMORY_DATA_SIZE_BYTE;
    cfg.loopMode           = DMA_MODE_NORMAL;
    cfg.priority           = DMA_PRIORITY_HIGH;
    DMA_Config(DMA1_Channel5, &cfg);

    DMA_ConfigStructInit(&cfg);
    cfg.peripheralBaseAddr = (uint32_t)&SPI1->DATA;
    cfg.memoryBaseAddr     = (uint32_t)g_spiTxBuf;
    cfg.dir                = DMA_DIR_PERIPHERAL_DST;
    cfg.bufferSize         = len;
    cfg.peripheralInc      = DMA_PERIPHERAL_INC_DISABLE;
    cfg.memoryInc          = DMA_MEMORY_INC_ENABLE;
    cfg.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    cfg.memoryDataSize     = DMA_MEMORY_DATA_SIZE_BYTE;
    cfg.loopMode           = DMA_MODE_NORMAL;
    cfg.priority           = DMA_PRIORITY_HIGH;
    DMA_Config(DMA1_Channel3, &cfg);

    DMA_ConfigStructInit(&cfg);
    cfg.peripheralBaseAddr = (uint32_t)&SPI1->DATA;
    cfg.memoryBaseAddr     = (uint32_t)g_spiRxBuf;
    cfg.dir                = DMA_DIR_PERIPHERAL_SRC;
    cfg.bufferSize         = len;
    cfg.peripheralInc      = DMA_PERIPHERAL_INC_DISABLE;
    cfg.memoryInc          = DMA_MEMORY_INC_ENABLE;
    cfg.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    cfg.memoryDataSize     = DMA_MEMORY_DATA_SIZE_BYTE;
    cfg.loopMode           = DMA_MODE_NORMAL;
    cfg.priority           = DMA_PRIORITY_HIGH;
    DMA_Config(DMA1_Channel2, &cfg);

    DMA_ClearIntFlag(DMA1_INT_FLAG_TC5);
    DMA_ClearIntFlag(DMA1_INT_FLAG_TC2);

    DMA_EnableInterrupt(DMA1_Channel5, DMA_INT_TC);
    DMA_EnableInterrupt(DMA1_Channel2, DMA_INT_TC);

    NVIC_EnableIRQRequest(DMA1_Channel5_IRQn, 1, 0);
    NVIC_EnableIRQRequest(DMA1_Channel2_IRQn, 1, 0);

    DMA_Enable(DMA1_Channel4);
    DMA_Enable(DMA1_Channel5);
    DMA_Enable(DMA1_Channel3);
    DMA_Enable(DMA1_Channel2);

    USART_EnableDMA(USART1, USART_DMA_TX);
    USART_EnableDMA(USART1, USART_DMA_RX);
    SPI_I2S_EnableDMA(SPI1, SPI_I2S_DMA_REQ_TX);
    SPI_I2S_EnableDMA(SPI1, SPI_I2S_DMA_REQ_RX);

    g_dmaRxCnt = 0;
    g_dmaDone  = 0;

    return PASSED;
}

/*!
 * @brief       Wait for both DMA receive channels
 *
 * @param       timeout: Maximum wait iterations
 *
 * @retval      PASSED or FAILED
 */
static uint8_t SPI_Xfer_Wait(uint32_t timeout)
{
    while (!g_dmaDone && timeout--)
    {

    }

    SPI_DmaShutdown();

    if (g_dmaDone)
    {
        g_dmaDone = 0;
    return PASSED;
    }
    return FAILED;
}

/*!
 * @brief       Handle USART1 DMA receive completion
 *
 * @param       None
 *
 * @retval      None
 */
void DMA1_Channel5_IRQHandler(void)
{
    if (DMA_ReadIntFlag(DMA1_INT_FLAG_TC5) != RESET)
    {
        DMA_ClearIntFlag(DMA1_INT_FLAG_TC5);
        DMA_Disable(DMA1_Channel5);
        if (++g_dmaRxCnt >= 2) g_dmaDone = 1;
    }
}

/*!
 * @brief       Handle SPI1 DMA receive completion
 *
 * @param       None
 *
 * @retval      None
 */
void DMA1_Channel2_IRQHandler(void)
{
    if (DMA_ReadIntFlag(DMA1_INT_FLAG_TC2) != RESET)
    {
        DMA_ClearIntFlag(DMA1_INT_FLAG_TC2);
        DMA_Disable(DMA1_Channel2);
        if (++g_dmaRxCnt >= 2) g_dmaDone = 1;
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

/**@} end of group SPI_DMA_Functions */

/**@} end of group SPI_DMA */
/**@} end of group Examples */
