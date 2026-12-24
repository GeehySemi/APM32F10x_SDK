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

/** @addtogroup USART_DMA
  @{
*/

/** @defgroup USART_DMA_Variables Variables
  @{
*/

/* Heartbeat request set by SysTick */
volatile uint8_t g_heartbeat = 0;
/* Circular DMA receive buffer */
static uint8_t  g_rxBuf[RX_BUF_SIZE];
/* DMA transmit buffer */
static uint8_t  g_txBuf[TX_BUF_SIZE];
/* Last processed DMA receive position */
static volatile uint16_t g_rxLast = 0;
/* DMA transmit busy flag */
static volatile uint8_t  g_txBusy = 0;
/* Echo FIFO storage */
static volatile uint8_t g_echoBuf[ECHO_BUF_SIZE];
/* Echo FIFO write position */
static volatile uint16_t g_echoHead = 0;
/* Echo FIFO read position */
static volatile uint16_t g_echoTail = 0;

/**@} end of group USART_DMA_Variables */

/** @defgroup USART_DMA_Functions Functions
  @{
*/

/*!
 * @brief       Configure USART1 pins and serial format
 *
 * @param       None
 *
 * @retval      None
 */
static void USART_HwInit(void)
{
    GPIO_Config_T gpio;
    USART_Config_T usart;

    RCM_EnableAPB2PeriphClock((RCM_APB2_PERIPH_T)(RCM_APB2_PERIPH_GPIOA | RCM_APB2_PERIPH_USART1));

    gpio.mode  = GPIO_MODE_AF_PP;  gpio.pin = GPIO_PIN_9;  gpio.speed = GPIO_SPEED_50MHz;
    GPIO_Config(GPIOA, &gpio);
    gpio.mode  = GPIO_MODE_IN_FLOATING; gpio.pin = GPIO_PIN_10; gpio.speed = GPIO_SPEED_50MHz;
    GPIO_Config(GPIOA, &gpio);

    USART_ConfigStructInit(&usart);
    usart.baudRate     = 115200;
    usart.mode         = USART_MODE_TX_RX;
    usart.parity       = USART_PARITY_NONE;
    usart.stopBits     = USART_STOP_BIT_1;
    usart.wordLength   = USART_WORD_LEN_8B;
    usart.hardwareFlow = USART_HARDWARE_FLOW_NONE;
    USART_Config(USART1, &usart);
    USART_Enable(USART1);
}

/*!
 * @brief       Configure circular RX DMA and normal TX DMA
 *
 * @param       None
 *
 * @retval      None
 */
void UART_DrvInit(void)
{
    DMA_Config_T dma;
    USART_HwInit();
    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_DMA1);

    DMA_ConfigStructInit(&dma);
    dma.peripheralBaseAddr = (uint32_t)&USART1->DATA;
    dma.memoryBaseAddr     = (uint32_t)g_rxBuf;
    dma.dir                = DMA_DIR_PERIPHERAL_SRC;
    dma.bufferSize         = RX_BUF_SIZE;
    dma.peripheralInc      = DMA_PERIPHERAL_INC_DISABLE;
    dma.memoryInc          = DMA_MEMORY_INC_ENABLE;
    dma.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    dma.memoryDataSize     = DMA_MEMORY_DATA_SIZE_BYTE;
    dma.loopMode           = DMA_MODE_CIRCULAR;
    dma.priority           = DMA_PRIORITY_MEDIUM;
    DMA_Config(DMA1_Channel5, &dma);
    DMA_Enable(DMA1_Channel5);
    USART_EnableDMA(USART1, USART_DMA_RX);

    USART_EnableInterrupt(USART1, USART_INT_IDLE);
    NVIC_EnableIRQRequest(USART1_IRQn, 1, 0);

    DMA_ConfigStructInit(&dma);
    dma.peripheralBaseAddr = (uint32_t)&USART1->DATA;
    dma.memoryBaseAddr     = (uint32_t)g_txBuf;
    dma.dir                = DMA_DIR_PERIPHERAL_DST;
    dma.bufferSize         = TX_BUF_SIZE;
    dma.peripheralInc      = DMA_PERIPHERAL_INC_DISABLE;
    dma.memoryInc          = DMA_MEMORY_INC_ENABLE;
    dma.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_BYTE;
    dma.memoryDataSize     = DMA_MEMORY_DATA_SIZE_BYTE;
    dma.loopMode           = DMA_MODE_NORMAL;
    dma.priority           = DMA_PRIORITY_MEDIUM;
    DMA_Config(DMA1_Channel4, &dma);
    USART_EnableDMA(USART1, USART_DMA_TX);

    DMA_EnableInterrupt(DMA1_Channel4, DMA_INT_TC);
    NVIC_EnableIRQRequest(DMA1_Channel4_IRQn, 1, 0);
}

/*!
 * @brief       Send data in bounded DMA blocks
 *
 * @param       data: Source buffer
 * @param       len: Transfer length in bytes
 *
 * @retval      None
 */
void UART_Send(const uint8_t *data, uint16_t len)
{
    if (data == 0 || len == 0) return;

    while (len > 0)
    {
        uint16_t count = (len > TX_BUF_SIZE) ? TX_BUF_SIZE : len;
        while (g_txBusy);

        /* The TX buffer is owned by DMA until completion. */
        DMA_Disable(DMA1_Channel4);
        for (uint16_t i = 0; i < count; i++)
            g_txBuf[i] = data[i];
        DMA_ClearIntFlag(DMA1_INT_FLAG_TC4);
        DMA_ConfigDataNumber(DMA1_Channel4, count);
        g_txBusy = 1;
        DMA_Enable(DMA1_Channel4);

        data += count;
        len -= count;
    }
}

/*!
 * @brief       Echo data reported by the USART idle interrupt
 *
 * @param       None
 *
 * @retval      None
 */
void UART_Process(void)
{
    uint8_t data[TX_BUF_SIZE];
    uint16_t len = 0;
    uint16_t tail = g_echoTail;

    /* The ISR publishes bytes by advancing the FIFO head. */
    while (tail != g_echoHead && len < TX_BUF_SIZE)
    {
        data[len++] = g_echoBuf[tail];
        tail = (tail + 1U) % ECHO_BUF_SIZE;
    }
    g_echoTail = tail;

    if (len > 0)
    {
        UART_Send(data, len);
        BOARD_LEDToggle(LED2);
    }
}

/*!
 * @brief       Queue newly received bytes on USART idle
 *
 * @param       None
 *
 * @retval      None
 */
void USART1_IRQHandler(void)
{
    if (USART_ReadStatusFlag(USART1, USART_FLAG_IDLE) == SET)
    {
        (void)USART_RxData(USART1);
        uint16_t last = g_rxLast;
        uint16_t total = RX_BUF_SIZE - DMA_ReadDataNumber(DMA1_Channel5);
        uint16_t newCnt = (total >= last) ? (total - last)
                                          : (total + RX_BUF_SIZE - last);
        for (uint16_t i = 0; i < newCnt; i++)
        {
            uint16_t head = g_echoHead;
            uint16_t next = (head + 1U) % ECHO_BUF_SIZE;
            if (next == g_echoTail)
            {
                break;
            }
            g_echoBuf[head] = g_rxBuf[(last + i) % RX_BUF_SIZE];
            g_echoHead = next;
        }
        g_rxLast = total % RX_BUF_SIZE;
    }
}

/*!
 * @brief       Handle TX DMA transfer completion
 *
 * @param       None
 *
 * @retval      None
 */
void DMA1_Channel4_IRQHandler(void)
{
    if (DMA_ReadIntFlag(DMA1_INT_FLAG_TC4) == SET)
    {
        DMA_ClearIntFlag(DMA1_INT_FLAG_TC4);
        DMA_Disable(DMA1_Channel4);
        g_txBusy = 0;
    }
}

/*!
 * @brief       Send heartbeat data and process received frames
 *
 * @param       None
 *
 * @retval      Does not return
 */
int main(void)
{
    SystemClockConfig();
    BOARD_LEDInit(LED2);
    SysTick_Config(SystemCoreClock / 1000);
    UART_DrvInit();

    while (1)
    {
        if (g_heartbeat)
        {
            g_heartbeat = 0;
            UART_Send((const uint8_t *)HB_STR, HB_LEN);
            BOARD_LEDToggle(LED2);
        }
        UART_Process();
    }
}

/**@} end of group USART_DMA_Functions */

/**@} end of group USART_DMA */
/**@} end of group Examples */
