/*!
 * @file        main.c
 *
 * @brief       Main program body
 *
 * @version     V1.0.5
 *
 * @date        2026-11-11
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

/** @addtogroup I2S_DMA
  @{
*/

/** @defgroup I2S_DMA_Variables Variables
  @{
*/

#define I2S_BUF_SIZE        32
#define I2S_DMA_TIMEOUT     ((uint32_t)0xFFFFF)

/* I2S3_TX is DMA2 channel 2. I2S2_RX is DMA1 channel 4. */
#define I2S3_TX_DMA_CHANNEL DMA2_Channel2
#define I2S2_RX_DMA_CHANNEL DMA1_Channel4

enum {FAILED, PASSED};

const uint16_t I2S3_Buffer_Tx[I2S_BUF_SIZE] =
{
    0x0102, 0x0304, 0x0506, 0x0708, 0x090A, 0x0B0C,
    0x0D0E, 0x0F10, 0x1112, 0x1314, 0x1516, 0x1718,
    0x191A, 0x1B1C, 0x1D1E, 0x1F20, 0x2122, 0x2324,
    0x2526, 0x2728, 0x292A, 0x2B2C, 0x2D2E, 0x2F30,
    0x3132, 0x3334, 0x3536, 0x3738, 0x393A, 0x3B3C,
    0x3D3E, 0x3F40
};

uint16_t I2S2_Buffer_Rx[I2S_BUF_SIZE];

/**@} end of group I2S_DMA_Variables */

/** @defgroup I2S_DMA_Functions Functions
  @{
*/

static uint8_t Buffercmp(uint16_t* pBuffer1, uint16_t* pBuffer2, uint16_t BufferLength);
static uint8_t Buffercmp24bits(uint16_t* pBuffer1, uint16_t* pBuffer2, uint16_t BufferLength);
static void I2S_ApplyConfig(I2S_DATA_LENGTH_T length, uint32_t audioDiv);
static void I2S_DmaPrepare(void);
static uint8_t I2S_DmaTransfer(void);

/*!
 * @brief       Move one I2S buffer with DMA
 *
 * @param       None
 *
 * @retval      None
 */
int main(void)
{
    SystemClockConfig();
    RCM_Configuration();
    GPIO_Configuration();

    BOARD_LEDInit(LED2);
    BOARD_LEDInit(LED3);
    BOARD_LEDOff(LED2);
    BOARD_LEDOff(LED3);

    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1 | RCM_AHB_PERIPH_DMA2);

    /* 16-bit extended, 48 kHz */
    I2S_ApplyConfig(I2S_DATA_LENGHT_16BEX, I2S_AUDIO_DIV_48K);
    if ((I2S_DmaTransfer() == PASSED) &&
        (Buffercmp(I2S2_Buffer_Rx, (uint16_t*)I2S3_Buffer_Tx, I2S_BUF_SIZE) == PASSED))
    {
        BOARD_LEDOn(LED2);
    }

    memset(I2S2_Buffer_Rx, 0, sizeof(I2S2_Buffer_Rx));

    /* 24-bit, 16 kHz */
    I2S_ApplyConfig(I2S_DATA_LENGHT_24B, I2S_AUDIO_DIV_16K);
    if ((I2S_DmaTransfer() == PASSED) &&
        (Buffercmp24bits(I2S2_Buffer_Rx, (uint16_t*)I2S3_Buffer_Tx, I2S_BUF_SIZE) == PASSED))
    {
        BOARD_LEDOn(LED3);
    }

    while (1)
    {
    }
}

/*!
 * @brief       Configure I2S2 as slave receiver and I2S3 as master transmitter
 *
 * @param       length: Sample length
 *
 * @param       audioDiv: Audio sample rate
 *
 * @retval      None
 */
static void I2S_ApplyConfig(I2S_DATA_LENGTH_T length, uint32_t audioDiv)
{
    I2S_Config_T i2sConfig;

    SPI_I2S_DisableDMA(SPI2, SPI_I2S_DMA_REQ_RX);
    SPI_I2S_DisableDMA(SPI3, SPI_I2S_DMA_REQ_TX);
    I2S_Disable(SPI3);
    I2S_Disable(SPI2);
    DMA_Disable(I2S2_RX_DMA_CHANNEL);
    DMA_Disable(I2S3_TX_DMA_CHANNEL);

    SPI_I2S_Reset(SPI3);
    SPI_I2S_Reset(SPI2);

    i2sConfig.standard = I2S_STANDARD_PHILLIPS;
    i2sConfig.length = length;
    i2sConfig.MCLKOutput = I2S_MCLK_OUTPUT_DISABLE;
    i2sConfig.audioDiv = (I2S_AUDIO_DIV_T)audioDiv;
    i2sConfig.polarity = I2S_CLKPOL_LOW;

    i2sConfig.mode = I2S_MODE_SLAVE_RX;
    I2S_Config(SPI2, &i2sConfig);

    i2sConfig.mode = I2S_MODE_MASTER_TX;
    I2S_Config(SPI3, &i2sConfig);
}

/*!
 * @brief       Load the I2S2 RX and I2S3 TX DMA channels
 *
 * @param       None
 *
 * @retval      None
 */
static void I2S_DmaPrepare(void)
{
    DMA_Config_T dmaConfig;

    DMA_Disable(I2S2_RX_DMA_CHANNEL);
    DMA_Disable(I2S3_TX_DMA_CHANNEL);

    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&SPI2->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)I2S2_Buffer_Rx;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_SRC;
    dmaConfig.bufferSize = I2S_BUF_SIZE;
    dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
    dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
    dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_HALFWORD;
    dmaConfig.memoryDataSize = DMA_MEMORY_DATA_SIZE_HALFWORD;
    dmaConfig.loopMode = DMA_MODE_NORMAL;
    dmaConfig.priority = DMA_PRIORITY_HIGH;
    dmaConfig.M2M = DMA_M2MEN_DISABLE;
    DMA_Config(I2S2_RX_DMA_CHANNEL, &dmaConfig);

    dmaConfig.peripheralBaseAddr = (uint32_t)&SPI3->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)I2S3_Buffer_Tx;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_DST;
    dmaConfig.priority = DMA_PRIORITY_LOW;
    DMA_Config(I2S3_TX_DMA_CHANNEL, &dmaConfig);

    DMA_ClearStatusFlag(DMA1_FLAG_TC4);
    DMA_ClearStatusFlag(DMA2_FLAG_TC2);
    DMA_Enable(I2S2_RX_DMA_CHANNEL);
    DMA_Enable(I2S3_TX_DMA_CHANNEL);
}

/*!
 * @brief       Transfer 32 half-words from I2S3 to I2S2 by DMA
 *
 * @param       None
 *
 * @retval      PASSED when the RX DMA completes, otherwise FAILED
 */
static uint8_t I2S_DmaTransfer(void)
{
    uint32_t timeout = I2S_DMA_TIMEOUT;

    I2S_DmaPrepare();

    /* Requests are armed before the master is enabled, so the first TXE is not missed */
    SPI_I2S_EnableDMA(SPI2, SPI_I2S_DMA_REQ_RX);
    SPI_I2S_EnableDMA(SPI3, SPI_I2S_DMA_REQ_TX);
    I2S_Enable(SPI2);
    I2S_Enable(SPI3);

    while (DMA_ReadStatusFlag(DMA1_FLAG_TC4) == RESET)
    {
        if (DMA_ReadStatusFlag(DMA1_FLAG_TERR4) == SET)
        {
            return FAILED;
        }

        if ((timeout--) == 0U)
        {
            return FAILED;
        }
    }

    I2S_Disable(SPI3);
    I2S_Disable(SPI2);
    SPI_I2S_DisableDMA(SPI2, SPI_I2S_DMA_REQ_RX);
    SPI_I2S_DisableDMA(SPI3, SPI_I2S_DMA_REQ_TX);
    DMA_Disable(I2S2_RX_DMA_CHANNEL);
    DMA_Disable(I2S3_TX_DMA_CHANNEL);
    return PASSED;
}

/*!
 * @brief       Configures the different system clocks
 *
 * @param       None
 *
 * @retval      None
 */
void RCM_Configuration(void)
{
    RCM_Reset();

    RCM_ConfigHSE(RCM_HSE_OPEN);
    if (RCM_WaitHSEReady() == SUCCESS)
    {
        FMC_EnablePrefetchBuffer();
        FMC_ConfigLatency(FMC_LATENCY_2);

        RCM_ConfigAHB(RCM_AHB_DIV_1);
        RCM_ConfigAPB2(RCM_APB_DIV_1);
        RCM_ConfigAPB1(RCM_APB_DIV_2);
        RCM_ConfigADCCLK(RCM_PCLK2_DIV_4);
        RCM_ConfigPLL(RCM_PLLSEL_HSE, RCM_PLLMF_9);

        RCM_EnablePLL();
        while (RCM_ReadStatusFlag(RCM_FLAG_PLLRDY) == RESET);

        RCM_ConfigSYSCLK(RCM_SYSCLK_SEL_PLL);
        while (RCM_ReadSYSCLKSource() != RCM_SYSCLK_SEL_PLL);
    }

    RCM_EnableAPB2PeriphClock((RCM_APB2_PERIPH_T)(RCM_APB2_PERIPH_GPIOA | RCM_APB2_PERIPH_GPIOB | RCM_APB2_PERIPH_AFIO));
    RCM_EnableAPB1PeriphClock((RCM_APB1_PERIPH_T)(RCM_APB1_PERIPH_SPI3 | RCM_APB1_PERIPH_SPI2));
}

/*!
 * @brief       Configures the different GPIO ports
 *
 * @param       None
 *
 * @retval      None
 */
void GPIO_Configuration(void)
{
    GPIO_Config_T gpioConfig;

    GPIO_ConfigPinRemap(GPIO_REMAP_SWJ_JTAGDISABLE);

    gpioConfig.pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_15;
    gpioConfig.mode = GPIO_MODE_IN_FLOATING;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    GPIO_Config(GPIOB, &gpioConfig);

    gpioConfig.pin = GPIO_PIN_3 | GPIO_PIN_5;
    gpioConfig.mode = GPIO_MODE_AF_PP;
    GPIO_Config(GPIOB, &gpioConfig);

    gpioConfig.pin = GPIO_PIN_15;
    gpioConfig.mode = GPIO_MODE_AF_PP;
    GPIO_Config(GPIOA, &gpioConfig);
}

/*!
 * @brief       Compare two 16-bit buffers
 *
 * @param       pBuffer1: First buffer
 *
 * @param       pBuffer2: Second buffer
 *
 * @param       BufferLength: Number of half-words
 *
 * @retval      PASSED or FAILED
 */
static uint8_t Buffercmp(uint16_t* pBuffer1, uint16_t* pBuffer2, uint16_t BufferLength)
{
    uint16_t i;

    for (i = 0U; i < BufferLength; i++)
    {
        if (pBuffer1[i] != pBuffer2[i])
        {
            return FAILED;
        }
    }

    return PASSED;
}

/*!
 * @brief       Compare buffers from a 24-bit I2S transfer
 *
 * @param       pBuffer1: Received buffer
 *
 * @param       pBuffer2: Transmitted buffer
 *
 * @param       BufferLength: Number of half-words
 *
 * @retval      PASSED or FAILED
 */
static uint8_t Buffercmp24bits(uint16_t* pBuffer1, uint16_t* pBuffer2, uint16_t BufferLength)
{
    uint16_t i;

    for (i = 0U; i < BufferLength; i++)
    {
        if (pBuffer1[i] != pBuffer2[i])
        {
            if (pBuffer1[i] != (pBuffer2[i] & 0xFF00))
            {
                return FAILED;
            }
        }
    }

    return PASSED;
}

/**@} end of group I2S_DMA_Functions */
/**@} end of group I2S_DMA */
/**@} end of group Examples */
