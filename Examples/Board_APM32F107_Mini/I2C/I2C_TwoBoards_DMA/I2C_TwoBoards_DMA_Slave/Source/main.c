/*!
 * @file        main.c
 *
 * @brief       I2C DMA slave: receive a buffer, then echo it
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
#define I2C_SLAVE_DIR_RX        0U
#define I2C_SLAVE_DIR_TX        1U

uint8_t txBuffer[I2C_BUFFER_SIZE];
uint8_t rxBuffer[I2C_BUFFER_SIZE];

static volatile uint8_t i2cRxComplete = 0U;
static volatile uint8_t slaveDirection = I2C_SLAVE_DIR_RX;

static void Delay(void);
static uint8_t BufferCmp(uint8_t *buf1, uint8_t *buf2, uint16_t size);
static void DMA_ChannelReload(DMA_Channel_T *channel, uint32_t address, uint16_t length);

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
    printf("I2C slave ready\r\n");

    while (1)
    {
        if (i2cRxComplete != 0U)
        {
            i2cRxComplete = 0U;
            if (BufferCmp(txBuffer, rxBuffer, I2C_BUFFER_SIZE) != 0U)
            {
                printf("I2C_TwoBoards Success\r\n");
                BOARD_LEDOn(LED2);
            }
            else
            {
                printf("I2C_TwoBoards Fail\r\n");
                BOARD_LEDOff(LED2);
            }
        }

        BOARD_LEDToggle(LED3);
        Delay();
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
    i2cConfig.ownAddress1 = I2C_OWN_ADDRESS;
    i2cConfig.ack = I2C_ACK_ENABLE;
    i2cConfig.clockSpeed = 100000;
    I2C_Config(I2C1, &i2cConfig);
    I2C_DisableDMA(I2C1);

    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&I2C1->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)rxBuffer;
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

    dmaConfig.dir = DMA_DIR_PERIPHERAL_SRC;
    dmaConfig.priority = DMA_PRIORITY_HIGH;
    DMA_Config(I2C1_RX_DMA_CHANNEL, &dmaConfig);
    DMA_Disable(I2C1_RX_DMA_CHANNEL);

    NVIC_EnableIRQRequest(I2C1_EV_IRQn, 1, 0);
    NVIC_EnableIRQRequest(I2C1_ER_IRQn, 1, 0);
    I2C_EnableInterrupt(I2C1, I2C_INT_EVT);
    I2C_EnableInterrupt(I2C1, I2C_INT_ERR);
    I2C_Enable(I2C1);
}

void I2C_EV_Isr(void)
{
    uint32_t sts2;

    if ((I2C1->STS1 & 0x00000002U) != 0U)
    {
        sts2 = I2C1->STS2;
        I2C_DisableDMA(I2C1);

        if ((sts2 & 0x00000004U) == 0U)
        {
            slaveDirection = I2C_SLAVE_DIR_RX;
            DMA_Disable(I2C1_TX_DMA_CHANNEL);
            DMA_ChannelReload(I2C1_RX_DMA_CHANNEL, (uint32_t)rxBuffer, I2C_BUFFER_SIZE);
            DMA_Enable(I2C1_RX_DMA_CHANNEL);
        }
        else
        {
            slaveDirection = I2C_SLAVE_DIR_TX;
            DMA_Disable(I2C1_RX_DMA_CHANNEL);
            DMA_ChannelReload(I2C1_TX_DMA_CHANNEL, (uint32_t)rxBuffer, I2C_BUFFER_SIZE);
            DMA_Enable(I2C1_TX_DMA_CHANNEL);
        }

        I2C_EnableDMA(I2C1);
    }

    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_STOP) == SET)
    {
        (void)I2C1->STS1;
        I2C1->CTRL1 = I2C1->CTRL1;
        I2C_EnableAcknowledge(I2C1);
        I2C_DisableDMA(I2C1);

        if ((slaveDirection == I2C_SLAVE_DIR_RX) &&
            (DMA_ReadDataNumber(I2C1_RX_DMA_CHANNEL) == 0U))
        {
            i2cRxComplete = 1U;
        }

        DMA_Disable(I2C1_TX_DMA_CHANNEL);
        DMA_Disable(I2C1_RX_DMA_CHANNEL);
    }
}

void I2C_ER_Isr(void)
{
    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_AE) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_AE);
        I2C_DisableDMA(I2C1);
        DMA_Disable(I2C1_TX_DMA_CHANNEL);
    }

    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_BERR) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_BERR);
    }

    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_AL) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_AL);
    }

    if (I2C_ReadStatusFlag(I2C1, I2C_FLAG_OVRUR) == SET)
    {
        I2C_ClearStatusFlag(I2C1, I2C_FLAG_OVRUR);
    }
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
