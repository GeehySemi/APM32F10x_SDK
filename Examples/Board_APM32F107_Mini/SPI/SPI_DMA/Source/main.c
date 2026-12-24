/*!
 * @file        main.c
 *
 * @brief       SPI full-duplex two-board transfer in DMA mode
 *
 * @version     V1.0.0
 *
 * @date        2026-11-09
 *
 * @attention
 *
 *  Copyright (C) 2020-2026 Geehy Semiconductor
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
#include "apm32f10x_dma.h"

/** @addtogroup Examples
  @{
*/

/** @addtogroup SPI_DMA
  @{
*/

/** @defgroup SPI_DMA_Variables Variables
  @{
*/

volatile uint32_t tick = 0;

static uint8_t txBuffer[BUFF_SIZE] =
{
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
    0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
    0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77
};
static volatile uint8_t rxBuffer[BUFF_SIZE] = {0x00};
static volatile uint8_t tcFlag = 0;

/**@} end of group SPI_DMA_Variables */

/** @defgroup SPI_DMA_Functions Functions
  @{
*/

static void USART_Init(void);
static void SPI_Init(void);
static void SPI_FlushRx(void);
static void SPI_DmaConfig(void);
static uint8_t SPI_TransferDma(void);
static uint8_t BufferCompare(uint8_t* buf1, volatile uint8_t* buf2, uint8_t size);
static void PrintBuffer(volatile uint8_t* buf, uint8_t size);
static void DelayMs(uint32_t ms);

/*!
 * @brief       Main program
 *
 * @param       None
 *
 * @retval      None
 */
int main(void)
{
    uint8_t result;

    SystemClockConfig();
    SysTick_Config(SystemCoreClock / 1000U);

    BOARD_LEDInit(LED2);
    BOARD_LEDInit(LED3);
    BOARD_LEDOff(LED2);
    BOARD_LEDOff(LED3);

    USART_Init();
    SPI_Init();

#ifdef SPI_MASTER
    printf("I am Master\r\n");
#else
    printf("I am Slave\r\n");
#endif

    result = SPI_TransferDma();
    PrintBuffer(rxBuffer, BUFF_SIZE);

    if ((result == PASSED) && (BufferCompare(txBuffer, rxBuffer, BUFF_SIZE) == PASSED))
    {
        printf("SPI_DMA succeed\r\n");
        BOARD_LEDOn(LED2);
    }
    else
    {
        printf("SPI_DMA failed\r\n");
        BOARD_LEDOff(LED2);
    }

    while (1)
    {
        DelayMs(1000U);
        BOARD_LEDToggle(LED3);
    }
}

/*!
 * @brief       Configure USART1 for printf
 *
 * @param       None
 *
 * @retval      None
 */
static void USART_Init(void)
{
    USART_Config_T usartConfig;

    usartConfig.baudRate = 115200;
    usartConfig.hardwareFlow = USART_HARDWARE_FLOW_NONE;
    usartConfig.mode = USART_MODE_TX;
    usartConfig.parity = USART_PARITY_NONE;
    usartConfig.stopBits = USART_STOP_BIT_1;
    usartConfig.wordLength = USART_WORD_LEN_8B;

    BOARD_COMInit(COM1, &usartConfig);
}

/*!
 * @brief       Configure SPI1 full-duplex pins and peripheral
 *
 * @param       None
 *
 * @retval      None
 *
 * @note        PA4 is hardware NSS. The master drives it low only while
 *              SPI1 is enabled, so the slave ignores idle SCK edges.
 */
static void SPI_Init(void)
{
    GPIO_Config_T gpioConfig;
    SPI_Config_T spiConfig;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_GPIOA | RCM_APB2_PERIPH_SPI1);

    GPIO_ConfigStructInit(&gpioConfig);
    gpioConfig.speed = GPIO_SPEED_50MHz;

#ifdef SPI_MASTER
    gpioConfig.pin = SPI_CS_PIN | SPI_SCK_PIN | SPI_MOSI_PIN;
    gpioConfig.mode = GPIO_MODE_AF_PP;
    GPIO_Config(SPI_GPIO_PORT, &gpioConfig);

    gpioConfig.pin = SPI_MISO_PIN;
    gpioConfig.mode = GPIO_MODE_IN_FLOATING;
    GPIO_Config(SPI_GPIO_PORT, &gpioConfig);
#else
    gpioConfig.pin = SPI_MISO_PIN;
    gpioConfig.mode = GPIO_MODE_AF_PP;
    GPIO_Config(SPI_GPIO_PORT, &gpioConfig);

    gpioConfig.pin = SPI_SCK_PIN | SPI_MOSI_PIN;
    gpioConfig.mode = GPIO_MODE_IN_FLOATING;
    GPIO_Config(SPI_GPIO_PORT, &gpioConfig);

    gpioConfig.pin = SPI_CS_PIN;
    gpioConfig.mode = GPIO_MODE_IN_PU;
    GPIO_Config(SPI_GPIO_PORT, &gpioConfig);
#endif

    SPI_ConfigStructInit(&spiConfig);
    spiConfig.direction = SPI_DIRECTION_2LINES_FULLDUPLEX;
#ifdef SPI_MASTER
    spiConfig.mode = SPI_MODE_MASTER;
#else
    spiConfig.mode = SPI_MODE_SLAVE;
#endif
    spiConfig.length = SPI_DATA_LENGTH_8B;
    spiConfig.polarity = SPI_CLKPOL_HIGH;
    spiConfig.phase = SPI_CLKPHA_1EDGE;
    spiConfig.nss = SPI_NSS_HARD;
    spiConfig.baudrateDiv = SPI_BAUDRATE_DIV_256;
    spiConfig.firstBit = SPI_FIRSTBIT_MSB;
    SPI_Config(SPI1, &spiConfig);

#ifdef SPI_MASTER
    SPI_EnableSSOutput(SPI1);
#else
    SPI_Enable(SPI1);
#endif
}

/*!
 * @brief       Discard leftover RX data and clear an overrun flag
 *
 * @param       None
 *
 * @retval      None
 */
static void SPI_FlushRx(void)
{
    uint8_t guard = 8U;

    while ((SPI_I2S_ReadStatusFlag(SPI1, SPI_FLAG_RXBNE) == SET) && (guard > 0U))
    {
        (void)SPI_I2S_RxData(SPI1);
        guard--;
    }

    (void)SPI_I2S_RxData(SPI1);
    (void)SPI_I2S_ReadStatusFlag(SPI1, SPI_FLAG_OVR);
}

/*!
 * @brief       Configure SPI1 RX DMA1 channel 2 and TX DMA1 channel 3
 *
 * @param       None
 *
 * @retval      None
 */
static void SPI_DmaConfig(void)
{
    DMA_Config_T dmaConfig;

    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);
    DMA_Disable(DMA1_Channel2);
    DMA_Disable(DMA1_Channel3);

    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&SPI1->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)txBuffer;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_DST;
    dmaConfig.bufferSize = BUFF_SIZE;
    dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
    dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
    dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    dmaConfig.memoryDataSize = DMA_MEMORY_DATA_SIZE_BYTE;
    dmaConfig.loopMode = DMA_MODE_NORMAL;
    dmaConfig.priority = DMA_PRIORITY_HIGH;
    dmaConfig.M2M = DMA_M2MEN_DISABLE;
    DMA_Config(DMA1_Channel3, &dmaConfig);

    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&SPI1->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)rxBuffer;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_SRC;
    dmaConfig.bufferSize = BUFF_SIZE;
    dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
    dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
    dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    dmaConfig.memoryDataSize = DMA_MEMORY_DATA_SIZE_BYTE;
    dmaConfig.loopMode = DMA_MODE_NORMAL;
    dmaConfig.priority = DMA_PRIORITY_VERYHIGH;
    dmaConfig.M2M = DMA_M2MEN_DISABLE;
    DMA_Config(DMA1_Channel2, &dmaConfig);

    DMA_ClearIntFlag(DMA1_INT_FLAG_TC2);
    DMA_EnableInterrupt(DMA1_Channel2, DMA_INT_TC);
    NVIC_EnableIRQRequest(DMA1_Channel2_IRQn, 1U, 0U);
}

/*!
 * @brief       Exchange BUFF_SIZE bytes with DMA
 *
 * @param       None
 *
 * @retval      PASSED or FAILED
 *
 * @note        RX DMA is enabled before TX DMA. The master asserts NSS,
 *              by enabling SPI1, only after the slave has armed both channels.
 */
static uint8_t SPI_TransferDma(void)
{
    uint32_t waitMs = 0U;

    tcFlag = 0U;
    SPI_FlushRx();
    SPI_DmaConfig();

#ifdef SPI_MASTER
    DelayMs(SLAVE_READY_DELAY);
#endif

    DMA_Enable(DMA1_Channel2);
    DMA_Enable(DMA1_Channel3);
    SPI_I2S_EnableDMA(SPI1, SPI_I2S_DMA_REQ_RX);

#ifdef SPI_MASTER
    SPI_Enable(SPI1);
#endif
    SPI_I2S_EnableDMA(SPI1, SPI_I2S_DMA_REQ_TX);

    while ((tcFlag == 0U) && (waitMs < SPI_WAIT_TIMEOUT_MS))
    {
        DelayMs(1U);
        waitMs++;
    }

    while ((SPI_I2S_ReadStatusFlag(SPI1, SPI_FLAG_BSY) == SET) &&
           (waitMs < (SPI_WAIT_TIMEOUT_MS + 200U)))
    {
        DelayMs(1U);
        waitMs++;
    }

    SPI_I2S_DisableDMA(SPI1, SPI_I2S_DMA_REQ_TX);
    SPI_I2S_DisableDMA(SPI1, SPI_I2S_DMA_REQ_RX);
    DMA_DisableInterrupt(DMA1_Channel2, DMA_INT_TC);
    DMA_Disable(DMA1_Channel3);
    DMA_Disable(DMA1_Channel2);
    NVIC_DisableIRQRequest(DMA1_Channel2_IRQn);
    SPI_Disable(SPI1);

    return (tcFlag != 0U) ? PASSED : FAILED;
}

/*!
 * @brief       Mark the SPI RX DMA transfer complete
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
        tcFlag = 1U;
    }
}

/*!
 * @brief       Compare two buffers
 *
 * @param       buf1: First buffer
 *
 * @param       buf2: Second buffer
 *
 * @param       size: Number of bytes
 *
 * @retval      PASSED if equal, otherwise FAILED
 */
static uint8_t BufferCompare(uint8_t* buf1, volatile uint8_t* buf2, uint8_t size)
{
    uint8_t i;

    for (i = 0U; i < size; i++)
    {
        if (buf1[i] != buf2[i])
        {
            return FAILED;
        }
    }

    return PASSED;
}

/*!
 * @brief       Print a buffer on USART1
 *
 * @param       buf: Buffer to print
 *
 * @param       size: Number of bytes
 *
 * @retval      None
 */
static void PrintBuffer(volatile uint8_t* buf, uint8_t size)
{
    uint8_t i;

    for (i = 0U; i < size; i++)
    {
        if ((i % 7U) == 0U)
        {
            printf("\r\n");
        }
        printf(" %02X ,", buf[i]);
    }
    printf("\r\n");
}

/*!
 * @brief       Block for the given number of milliseconds
 *
 * @param       ms: Delay in milliseconds
 *
 * @retval      None
 */
static void DelayMs(uint32_t ms)
{
    tick = 0U;
    while (tick < ms)
    {
    }
}

#if defined (__CC_ARM) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))

/*!
 * @brief       Redirect printf to USART1
 *
 * @param       ch: Character to send
 *
 * @param       f: File pointer, unused
 *
 * @retval      The character sent
 */
int fputc(int ch, FILE* f)
{
    (void)f;
    USART_TxData(DEBUG_USART, (uint8_t)ch);
    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
    {
    }
    return ch;
}

#elif defined (__ICCARM__)

/*!
 * @brief       Redirect printf to USART1
 *
 * @param       handle: File handle, unused
 *
 * @param       buffer: Data to send
 *
 * @param       size: Number of bytes
 *
 * @retval      Number of bytes sent
 *
 * @note        The IAR Normal library has no FILE type. printf calls __write.
 */
size_t __write(int handle, const unsigned char* buffer, size_t size)
{
    size_t i;

    (void)handle;
    for (i = 0U; i < size; i++)
    {
        USART_TxData(DEBUG_USART, buffer[i]);
        while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
        {
        }
    }
    return size;
}

#elif defined (__GNUC__)

int __io_putchar(int ch)
{
    USART_TxData(DEBUG_USART, (uint8_t)ch);
    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
    {
    }
    return ch;
}

int _write(int file, char* ptr, int len)
{
    int i;

    (void)file;
    for (i = 0; i < len; i++)
    {
        __io_putchar(*ptr++);
    }
    return len;
}

#else
#warning Not supported compiler type
#endif

/**@} end of group SPI_DMA_Functions */
/**@} end of group SPI_DMA */
/**@} end of group Examples */
