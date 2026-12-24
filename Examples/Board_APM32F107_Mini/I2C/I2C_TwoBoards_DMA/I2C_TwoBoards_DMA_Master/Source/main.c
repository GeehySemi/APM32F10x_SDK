/*!
 * @file        main.c
 *
 * @brief       I2C DMA master: send a buffer, then receive the slave echo
 *
 * @version     V1.0.5
 *
 * @date        2026-11-11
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

#include "main.h"

#define I2C1_TX_DMA_CHANNEL     DMA1_Channel6
#define I2C1_RX_DMA_CHANNEL     DMA1_Channel7

uint8_t txBuffer[I2C_BUFFER_SIZE];
uint8_t rxBuffer[I2C_BUFFER_SIZE];

static void Delay(void);
static uint8_t BufferCmp(uint8_t *buf1, uint8_t *buf2, uint16_t size);
static void DMA_ChannelReload(DMA_Channel_T *channel, uint32_t address, uint16_t length);
static void I2C_MasterAbort(void);
static uint8_t I2C_WaitBusy(void);
static uint8_t I2C_StartAndAddress(I2C_DIRECTION_T direction);
static uint8_t I2C_WaitAddr(void);
static uint8_t I2C_WaitFlag(I2C_FLAG_T flag);
static uint8_t DMA_WaitComplete(DMA_FLAG_T completeFlag, DMA_FLAG_T errorFlag);
static uint8_t I2C_MasterTransmit(void);
static uint8_t I2C_MasterReceive(void);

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

    if (I2C_MasterTransmit() == 0U)
    {
        BOARD_LEDOn(LED3);
        while (1)
        {
        }
    }

    Delay();

    if (I2C_MasterReceive() == 0U)
    {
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

static void Delay(void)
{
    volatile uint32_t delay = 0xFFFFF;

    while (delay--)
    {
    }
}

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

    I2C_EnableGenerateStop(I2C1);
    I2C_DisableDMA(I2C1);
    I2C_DisableDMALastTransfer(I2C1);
    DMA_Disable(I2C1_TX_DMA_CHANNEL);
    DMA_Disable(I2C1_RX_DMA_CHANNEL);
}

static uint8_t I2C_WaitBusy(void)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    while (I2C_ReadStatusFlag(I2C1, I2C_FLAG_BUSBSY) == SET)
    {
        if ((timeout--) == 0U)
        {
            printf("I2C_TwoBoards Fail: bus busy\r\n");
            return 0U;
        }
    }

    return 1U;
}

static uint8_t I2C_StartAndAddress(I2C_DIRECTION_T direction)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    I2C_EnableGenerateStart(I2C1);

    /* STARTFLG clears on a STS1 read followed by a DATA write. Do not read STS2 here. */
    while ((I2C1->STS1 & 0x00000001U) == 0U)
    {
        if ((timeout--) == 0U)
        {
            printf("I2C_TwoBoards Fail: start timeout\r\n");
            return 0U;
        }
    }

    I2C_Tx7BitAddress(I2C1, I2C_SLAVE_ADDRESS, direction);
    return 1U;
}

static uint8_t I2C_WaitAddr(void)
{
    uint32_t timeout = I2CT_FLAG_TIMEOUT;

    while ((I2C1->STS1 & 0x00000002U) == 0U)
    {
        if ((I2C1->STS1 & 0x00000400U) != 0U)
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

void I2C_Init(void)
{
    GPIO_Config_T gpioConfig;
    I2C_Config_T i2cConfig;
    DMA_Config_T dmaConfig;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_GPIOB | RCM_APB2_PERIPH_AFIO);
    RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_I2C1);
    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);

    GPIO_SetBit(GPIOB, GPIO_PIN_6 | GPIO_PIN_7);
    gpioConfig.mode = GPIO_MODE_AF_OD;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    gpioConfig.pin = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_Config(GPIOB, &gpioConfig);

    I2C_Reset(I2C1);
    i2cConfig.mode = I2C_MODE_I2C;
    i2cConfig.dutyCycle = I2C_DUTYCYCLE_2;
    i2cConfig.ackAddress = I2C_ACK_ADDRESS_7BIT;
    i2cConfig.ownAddress1 = 0x00;
    i2cConfig.ack = I2C_ACK_ENABLE;
    i2cConfig.clockSpeed = 100000;
    I2C_Config(I2C1, &i2cConfig);
    I2C_DisableDMA(I2C1);
    I2C_DisableDMALastTransfer(I2C1);

    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&I2C1->DATA;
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

static uint8_t I2C_MasterTransmit(void)
{
    if (I2C_WaitBusy() == 0U)
    {
        return 0U;
    }

    DMA_ChannelReload(I2C1_TX_DMA_CHANNEL, (uint32_t)txBuffer, I2C_BUFFER_SIZE);
    I2C_DisableDMA(I2C1);

    if (I2C_StartAndAddress(I2C_DIRECTION_TX) == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    if (I2C_WaitAddr() == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    /* ADDR is set and STS1 has been read. Clear it, then TXBE can request DMA. */
    (void)I2C1->STS2;
    DMA_Enable(I2C1_TX_DMA_CHANNEL);
    I2C_EnableDMA(I2C1);

    if (DMA_WaitComplete(DMA1_FLAG_TC6, DMA1_FLAG_TERR6) == 0U)
    {
        printf("I2C_TwoBoards Fail: tx dma timeout\r\n");
        I2C_MasterAbort();
        return 0U;
    }

    if (I2C_WaitFlag(I2C_FLAG_BTC) == 0U)
    {
        printf("I2C_TwoBoards Fail: tx btf timeout\r\n");
        I2C_MasterAbort();
        return 0U;
    }

    I2C_EnableGenerateStop(I2C1);
    I2C_DisableDMA(I2C1);
    DMA_Disable(I2C1_TX_DMA_CHANNEL);
    return 1U;
}

static uint8_t I2C_MasterReceive(void)
{
    if (I2C_WaitBusy() == 0U)
    {
        return 0U;
    }

    DMA_ChannelReload(I2C1_RX_DMA_CHANNEL, (uint32_t)rxBuffer, I2C_BUFFER_SIZE);
    I2C_EnableAcknowledge(I2C1);
    I2C_EnableDMALastTransfer(I2C1);
    I2C_DisableDMA(I2C1);

    if (I2C_StartAndAddress(I2C_DIRECTION_RX) == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

    if (I2C_WaitAddr() == 0U)
    {
        I2C_MasterAbort();
        return 0U;
    }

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

int fputc(int ch, FILE *f)
{
    (void)f;
    USART_TxData(DEBUG_USART, (uint8_t)ch);
    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
    {
    }
    return ch;
}

#elif defined (__GNUC__)

int __io_putchar(int ch)
{
    USART_TxData(DEBUG_USART, ch);
    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET)
    {
    }
    return ch;
}

int _write(int file, char *ptr, int len)
{
    int i;
    (void)file;
    for (i = 0; i < len; i++)
    {
        __io_putchar(*ptr++);
    }
    return len;
}

#endif
