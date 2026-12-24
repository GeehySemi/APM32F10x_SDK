/*!
 * @file        main.c
 *
 * @brief       Main program body
 *
 * @version     V1.0.5
 *
 * @date        2026-11-09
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

/** @addtogroup I2C_TwoBoards_DMA_Master
  @{
*/

/** @defgroup I2C_TwoBoards_DMA_Master_Variables Variables
  @{
*/

/* I2C1_TX is DMA1 channel 6, I2C1_RX is DMA1 channel 7 */
#define I2C1_TX_DMA_CHANNEL     DMA1_Channel6
#define I2C1_RX_DMA_CHANNEL     DMA1_Channel7

uint8_t txBuffer[I2C_BUFFER_SIZE];
uint8_t rxBuffer[I2C_BUFFER_SIZE];

/**@} end of group I2C_TwoBoards_DMA_Master_Variables */

/** @defgroup I2C_TwoBoards_DMA_Master_Functions Functions
  @{
*/

static void Delay(void);
static uint8_t BufferCmp(uint8_t *buf1, uint8_t *buf2, uint16_t size);
static void DMA_ChannelReload(DMA_Channel_T *channel, uint32_t address, uint16_t length);
static void I2C_MasterAbort(void);
static void I2C_PinPrepare(void);
static uint8_t I2C_WaitBusy(void);
static uint8_t I2C_WaitStart(void);
static uint8_t I2C_WaitFlag(I2C_FLAG_T flag);
static uint8_t I2C_WaitAddr(void);
static uint8_t DMA_WaitComplete(DMA_FLAG_T completeFlag, DMA_FLAG_T errorFlag);
static uint8_t I2C_MasterTransmit(void);
static uint8_t I2C_MasterReceive(void);

/*!
 * @brief       Master DMA transfer: send a buffer, then receive the slave echo
 *
 * @param       None
 *
 * @retval      None
 */
int main(void)
{
    uint32_t i;

    SystemClockConfig();

    for (i = 0U; i < I2C_BUFFER_SIZE; i++)
    {
        txBuffer[i] = (uint8_t)i;
        rxBuffer[i] = 0xFFU;
    }

    BOARD_LEDInit(LED2);
    BOARD_LEDInit(LED3);
    BOARD_LEDOff(LED2);
    BOARD_LEDOff(LED3);

    I2C_Init();
    USART_Init();

    printf("I2C master board\r\n");

    /* 1st transfer: master writes txBuffer. The slave stores it by DMA. */
    if (I2C_MasterTransmit() == 0U)
    {
        BOARD_LEDOn(LED3);

        while (1)
        {
        }
    }

    /* Let the slave finish the STOP interrupt before the read starts */
    Delay();

    /* 2nd transfer: slave echoes the buffer, master reads it by DMA */
    if (I2C_MasterReceive() == 0U)
    {
        printf("I2C_TwoBoards Fail: master receive error\r\n");
        BOARD_LEDOn(LED3);

        while (1)
        {
        }
    }

    if (BufferCmp(txBuffer, rxBuffer, I2C_BUFFER_SIZE) != 0U)
    {
        printf("I2C_TwoBoards Success\r\n");
        BOARD_LEDOn(LED2);
    }
    else
    {
        printf("I2C_TwoBoards Fail\r\n");
        BOARD_LEDOn(LED3);
    }

    while (1)
    {
    }
}

/*!
 * @brief       Software delay between the write and the read
 *
 * @param       None
 *
 * @retval      None
 */
static void Delay(void)
{
    volatile uint32_t delay = 0xFFFFF;

    while (delay--)
    {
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
 * @retval      1 when equal, 0 when different
 */
static uint8_t BufferCmp(uint8_t *buf1, uint8_t *buf2, uint16_t size)
{
    uint16_t i;

    for (i = 0U; i < size; i++)
    {
        if (buf1[i] != buf2[i])
        {
            return 0U;
        }
    }

    return 1U;
}

/*!
 * @brief       Point a disabled DMA channel at a new buffer. The channel stays disabled.
 *
 * @param       channel: DMA1 channel 6 (TX) or channel 7 (RX)
 *
 * @param       address: Memory address
 *
 * @param       length: Number of bytes
 *
 * @retval      None
 */
static void DMA_ChannelReload(DMA_Channel_T *channel, uint32_t address, uint16_t length)
{
    DMA_Disable(channel);
    channel->CHMADDR = address;
    DMA_ConfigDataNumber(channel, length);

    if (channel == I2C1_TX_DMA_CHANNEL)
    {
        DMA_ClearStatusFlag(DMA1_FLAG_GINT6);
    }
    else
    {
        DMA_ClearStatusFlag(DMA1_FLAG_GINT7);
    }
}

/*!
 * @brief       Release the bus after a failed master transfer
 *
 * @param       None
 *
 * @retval      None
 */
static void I2C_MasterAbort(void)
{
    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_AE) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_AE);
    }

    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_BERR) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_BERR);
    }

    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_AL) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_AL);
    }

    I2C_EnableGenerateStop(I2C1);
    I2C_DisableDMA(I2C1);
    I2C_DisableDMALastTransfer(I2C1);
    DMA_Disable(I2C1_TX_DMA_CHANNEL);
    DMA_Disable(I2C1_RX_DMA_CHANNEL);
}

/*!
 * @brief       Release SCL/SDA before switching them to open-drain
 *
 * @param       None
 *
 * @retval      None
 *
 * @note        ODR resets to 0. An open-drain pin with ODR = 0 drives the bus
 *              low, so the master cannot produce a START condition.
 */
static void I2C_PinPrepare(void)
{
    GPIO_Config_T gpioConfig;

    GPIO_SetBit(GPIOB, GPIO_PIN_6 | GPIO_PIN_7);

    gpioConfig.mode = GPIO_MODE_AF_OD;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    gpioConfig.pin = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_Config(GPIOB, &gpioConfig);
}

/*!
 * @brief       Generate START and wait until it is detected
 *
 * @param       None
 *
 * @retval      1 when START is set, 0 on bus error or timeout
 *
 * @note        SCL and SDA must already be high. Without pull-ups the
 *              open-drain pins cannot rise, and STARTFLG stays clear.
 */
static uint8_t I2C_WaitStart(void)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    I2C_EnableGenerateStart(I2C1);

    while (I2C_ReadEventStatus(I2C1, I2C_EVENT_MASTER_MODE_SELECT) == ERROR)
    {
        if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_BERR) == SET)
        {
            return 0U;
        }

        if ((timeout--) == 0U)
        {
            return 0U;
        }
    }

    return 1U;
}

/*!
 * @brief       Wait until the I2C bus is idle
 *
 * @param       None
 *
 * @retval      1 on success, 0 on timeout
 */
static uint8_t I2C_WaitBusy(void)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    while (I2C_ReadStatusFlag(I2C1, I2C_FLAG_BUSBSY) == SET)
    {
        if ((timeout--) == 0U)
        {
            return 0U;
        }
    }

    return 1U;
}

/*!
 * @brief       Wait until the address phase finishes, without reading STS2
 *
 * @param       None
 *
 * @retval      1 when ADDR is set, 0 on NACK or timeout
 *
 * @note        Reading STS2 clears ADDR. DMA must be enabled before that read,
 *              otherwise the TXBE request raised by the clear is missed.
 */
static uint8_t I2C_WaitAddr(void)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    while (I2C_ReadStatusFlag(I2C1, I2C_FLAG_ADDR) == RESET)
    {
        if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_AE) == SET)
        {
            printf("I2C_TwoBoards Fail: address nack\r\n");
            return 0U;
        }

        if ((timeout--) == 0U)
        {
            printf("I2C_TwoBoards Fail: address timeout\r\n");
            return 0U;
        }
    }

    return 1U;
}

/*!
 * @brief       Wait until an I2C status flag is set
 *
 * @param       flag: Flag to wait for
 *
 * @retval      1 when the flag is set, 0 on timeout
 */
static uint8_t I2C_WaitFlag(I2C_FLAG_T flag)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    while (I2C_ReadStatusFlag(I2C1, flag) == RESET)
    {
        if ((timeout--) == 0U)
        {
            return 0U;
        }
    }

    return 1U;
}

/*!
 * @brief       Wait until a DMA transfer completes
 *
 * @param       completeFlag: Transfer-complete flag
 *
 * @param       errorFlag: Transfer-error flag
 *
 * @retval      1 on completion, 0 on error or timeout
 */
static uint8_t DMA_WaitComplete(DMA_FLAG_T completeFlag, DMA_FLAG_T errorFlag)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    while (DMA_ReadStatusFlag(completeFlag) == RESET)
    {
        if (DMA_ReadStatusFlag(errorFlag) == SET)
        {
            return 0U;
        }

        if ((timeout--) == 0U)
        {
            return 0U;
        }
    }

    return 1U;
}

/*!
 * @brief       Configure I2C1 and the two DMA channels used for its data register
 *
 * @param       None
 *
 * @retval      None
 *
 * @note        DMA requests stay disabled until the address phase has finished.
 *              TXE is already set while the bus is idle, so enabling them
 *              earlier would push the buffer out before START.
 */
void I2C_Init(void)
{
    I2C_Config_T i2cConfig;
    DMA_Config_T dmaConfig;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_GPIOB | RCM_APB2_PERIPH_AFIO);
    RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_I2C1);
    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);
    I2C_PinPrepare();

    I2C_Reset(I2C1);
    i2cConfig.mode = I2C_MODE_I2C;
    i2cConfig.dutyCycle = I2C_DUTYCYCLE_2;
    i2cConfig.ackAddress = I2C_ACK_ADDRESS_7BIT;
    i2cConfig.ownAddress1 = 0xC0;
    i2cConfig.ack = I2C_ACK_ENABLE;
    i2cConfig.clockSpeed = 100000;
    I2C_Config(I2C1, &i2cConfig);
    I2C_DisableDMA(I2C1);
    I2C_DisableDMALastTransfer(I2C1);

    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)(&I2C1->DATA);
    dmaConfig.memoryBaseAddr = (uint32_t)txBuffer;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_DST;
    dmaConfig.bufferSize = I2C_BUFFER_SIZE;
    dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
    dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
    dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    dmaConfig.memoryDataSize = DMA_MEMORY_DATA_SIZE_BYTE;
    dmaConfig.loopMode = DMA_MODE_NORMAL;
    dmaConfig.priority = DMA_PRIORITY_LOW;
    dmaConfig.M2M = DMA_M2MEN_DISABLE;
    DMA_Config(I2C1_TX_DMA_CHANNEL, &dmaConfig);
    DMA_Disable(I2C1_TX_DMA_CHANNEL);

    dmaConfig.memoryBaseAddr = (uint32_t)rxBuffer;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_SRC;
    dmaConfig.priority = DMA_PRIORITY_HIGH;
    DMA_Config(I2C1_RX_DMA_CHANNEL, &dmaConfig);
    DMA_Disable(I2C1_RX_DMA_CHANNEL);

    I2C_Enable(I2C1);
}

/*!
 * @brief       Write txBuffer to the slave. Payload bytes are moved by DMA.
 *
 * @param       None
 *
 * @retval      1 on success, 0 on timeout or DMA error
 */
static uint8_t I2C_MasterTransmit(void)
{
    if (I2C_WaitBusy() == 0U)
    {
        printf("I2C_TwoBoards Fail: bus busy\r\n");
        return 0U;
    }

    /* Program the channel while it is disabled. Do not enable it yet. */
    DMA_ChannelReload(I2C1_TX_DMA_CHANNEL, (uint32_t)txBuffer, I2C_BUFFER_SIZE);
    I2C_DisableDMA(I2C1);

    if (I2C_WaitStart() == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    /* Writing DATA clears START. This byte is the slave address, not payload. */
    I2C_Tx7BitAddress(I2C1, I2C_SLAVE_ADDRESS, I2C_DIRECTION_TX);

    if (I2C_WaitAddr() == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    /*
     * Close the address phase before any payload byte is written.
     * TXBE stays 1 after ADDR is cleared, and DMAEN generates a request
     * while TXBE is 1, so the channel is enabled immediately afterwards.
     */
    (void)I2C1->STS2;
    DMA_Enable(I2C1_TX_DMA_CHANNEL);
    I2C_EnableDMA(I2C1);

    if (DMA_WaitComplete(DMA1_FLAG_TC6, DMA1_FLAG_TERR6) == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    /* BTC: DATA is empty and the last byte is leaving the shift register */
    if (I2C_WaitFlag(I2C_FLAG_BTC) == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    I2C_EnableGenerateStop(I2C1);
    I2C_DisableDMA(I2C1);
    DMA_Disable(I2C1_TX_DMA_CHANNEL);

    return 1U;
}

/*!
 * @brief       Read the echoed buffer from the slave. Payload bytes are moved by DMA.
 *
 * @param       None
 *
 * @retval      1 on success, 0 on timeout or DMA error
 *
 * @note        LAST makes the master NACK the final byte. I2C_BUFFER_SIZE must be
 *              greater than 1; a single-byte read needs a different NACK sequence.
 */
static uint8_t I2C_MasterReceive(void)
{
#if (I2C_BUFFER_SIZE < 2)
#error I2C_BUFFER_SIZE must be at least 2 for DMA last-transfer reception
#endif

    if (I2C_WaitBusy() == 0U)
    {
        printf("I2C_TwoBoards Fail: bus busy\r\n");
        return 0U;
    }

    DMA_ChannelReload(I2C1_RX_DMA_CHANNEL, (uint32_t)rxBuffer, I2C_BUFFER_SIZE);
    I2C_EnableAcknowledge(I2C1);
    I2C_EnableDMALastTransfer(I2C1);
    I2C_DisableDMA(I2C1);

    if (I2C_WaitStart() == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    I2C_Tx7BitAddress(I2C1, I2C_SLAVE_ADDRESS, I2C_DIRECTION_RX);

    if (I2C_WaitAddr() == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    /* RXNE is still 0, so the DMA request cannot fire before ADDR is cleared. */
    DMA_Enable(I2C1_RX_DMA_CHANNEL);
    I2C_EnableDMA(I2C1);
    (void)I2C1->STS2;

    if (DMA_WaitComplete(DMA1_FLAG_TC7, DMA1_FLAG_TERR7) == 0U)
    {
        printf("I2C_TwoBoards Fail: rx dma timeout\r\n");
        I2C_MasterAbort();
        return 0U;
    }

    I2C_EnableGenerateStop(I2C1);
    I2C_DisableDMALastTransfer(I2C1);
    I2C_DisableDMA(I2C1);
    DMA_Disable(I2C1_RX_DMA_CHANNEL);
    I2C_EnableAcknowledge(I2C1);

    return 1U;
}

/*!
 * @brief       USART1 configuration, 115200 8N1
 *
 * @param       None
 *
 * @retval      None
 */
void USART_Init(void)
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

#if defined (__CC_ARM) || defined (__ICCARM__) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))

/*!
 * @brief       Redirect printf to the debug USART
 *
 * @param       ch: Character to send
 *
 * @param       f: File pointer, unused
 *
 * @retval      The character sent
 */
int fputc(int ch, FILE *f)
{
    USART_TxData(DEBUG_USART, (uint8_t)ch);

    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
    {
    }

    return (ch);
}

#elif defined (__GNUC__)

/*!
 * @brief       Redirect printf to the debug USART
 *
 * @param       ch: Character to send
 *
 * @retval      The character sent
 */
int __io_putchar(int ch)
{
    USART_TxData(DEBUG_USART, ch);

    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
    {
    }

    return ch;
}

/*!
 * @brief       Redirect write() to the debug USART
 *
 * @param       file: File handle, unused
 *
 * @param       ptr: Buffer to send
 *
 * @param       len: Number of bytes
 *
 * @retval      Number of bytes sent
 */
int _write(int file, char *ptr, int len)
{
    int i;

    for (i = 0; i < len; i++)
    {
        __io_putchar(*ptr++);
    }

    return len;
}

#else
#warning Not supported compiler type
#endif

/**@} end of group I2C_TwoBoards_DMA_Master_Functions */
/**@} end of group I2C_TwoBoards_DMA_Master */
/**@} end of group Examples */
