/*!
 * @file        main.c
 *
 * @brief       CAN normal-mode communication between two boards
 *
 * @version     V1.0.0
 *
 * @date        2026-11-13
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
#include <string.h>

/** @addtogroup Examples
  @{
*/

/** @addtogroup CAN_Normal
  @{
*/

/** @defgroup CAN_Normal_Variables Variables
  @{
*/

volatile uint32_t tick = 0;

static uint8_t txData[8];
static uint8_t rxData[8];
static volatile uint8_t rxFlag = 0;

/**@} end of group CAN_Normal_Variables */

/** @defgroup CAN_Normal_Functions Functions
  @{
*/

static void USART_Init(void);
static void CAN_GPIO_Init(void);
static void CAN_Config_Init(void);
static uint32_t CAN_Transfer(const uint8_t* buffer, uint8_t len);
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
    uint8_t temp[8];
    uint8_t i;

    SystemClockConfig();
    SysTick_Config(SystemCoreClock / 1000U);

    USART_Init();
    BOARD_LEDInit(LED2);
    BOARD_LEDOff(LED2);

    CAN_GPIO_Init();
    CAN_Config_Init();

    DelayMs(200U);

#if defined(IS_FIRST_BOARD)
    printf("I am first board\r\n");

    txData[0] = 0x01U;
    txData[1] = 0x02U;
    txData[2] = 0x02U;
    txData[3] = 0x03U;
    txData[4] = 0x04U;
    txData[5] = 0x05U;
    txData[6] = 0x06U;
    txData[7] = 0x07U;

    if (CAN_Transfer(txData, 8U) != 0U)
    {
        printf("CAN TX failed\r\n");
    }
#else
    printf("I am second board\r\n");
#endif

    while (1)
    {
        if (rxFlag == 1U)
        {
            memcpy(temp, rxData, sizeof(temp));
            rxFlag = 0U;

            for (i = 0U; i < sizeof(temp); i++)
            {
                printf("RX DATA[%d]:0x%X\r\n", i, temp[i]);
            }

#if !defined(IS_FIRST_BOARD)
            txData[0] = 0x11U;
            txData[1] = 0x12U;
            txData[2] = 0x12U;
            txData[3] = 0x13U;
            txData[4] = 0x14U;
            txData[5] = 0x15U;
            txData[6] = 0x16U;
            txData[7] = 0x17U;

            if (CAN_Transfer(txData, 8U) != 0U)
            {
                printf("CAN TX failed\r\n");
            }
#endif
        }

        BOARD_LEDToggle(LED2);
        DelayMs(500U);
    }
}

/*!
 * @brief       Configure CAN1 remap pins
 *
 * @param       None
 *
 * @retval      None
 *
 * @note        Remap 1 uses PB9 as TX and PB8 as RX. The default PA12/PA11
 *              pins are the USB pins on this connectivity-line device.
 */
static void CAN_GPIO_Init(void)
{
    GPIO_Config_T gpioConfig;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_AFIO | RCM_APB2_PERIPH_GPIOB);
    GPIO_ConfigPinRemap(GPIO_REMAP1_CAN1);

    gpioConfig.pin = GPIO_PIN_9;
    gpioConfig.mode = GPIO_MODE_AF_PP;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    GPIO_Config(GPIOB, &gpioConfig);

    gpioConfig.pin = GPIO_PIN_8;
    gpioConfig.mode = GPIO_MODE_IN_PU;
    GPIO_Config(GPIOB, &gpioConfig);
}

/*!
 * @brief       Configure CAN1 for 125 kbps normal mode
 *
 * @param       None
 *
 * @retval      None
 *
 * @note        PCLK1 is 36 MHz. One bit is 1 + 11 + 4 time quanta.
 *              Baud rate = 36 MHz / (18 x 16) = 125 kbps.
 */
static void CAN_Config_Init(void)
{
    CAN_Config_T canConfig;
    CAN_FilterConfig_T filterConfig;

    RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_CAN1);

    CAN_Reset(CAN1);
    CAN_ConfigStructInit(&canConfig);
    canConfig.autoBusOffManage = DISABLE;
    canConfig.autoWakeUpMode = DISABLE;
    canConfig.nonAutoRetran = DISABLE;
    canConfig.rxFIFOLockMode = DISABLE;
    canConfig.txFIFOPriority = DISABLE;
    canConfig.mode = CAN_MODE_NORMAL;
    canConfig.syncJumpWidth = CAN_SJW_1;
    canConfig.timeSegment1 = CAN_TIME_SEGMENT1_11;
    canConfig.timeSegment2 = CAN_TIME_SEGMENT2_4;
    canConfig.prescaler = 18;
    CAN_Config(CAN1, &canConfig);

    filterConfig.filterNumber = 0;
    filterConfig.filterMode = CAN_FILTER_MODE_IDMASK;
    filterConfig.filterScale = CAN_FILTER_SCALE_32BIT;
    filterConfig.filterIdHigh = 0x0000;
    filterConfig.filterIdLow = 0x0000;
    filterConfig.filterMaskIdHigh = 0x0000;
    filterConfig.filterMaskIdLow = 0x0000;
    filterConfig.filterFIFO = CAN_FILTER_FIFO_0;
    filterConfig.filterActivation = ENABLE;
    CAN_ConfigFilter(&filterConfig);

    CAN_EnableInterrupt(CAN1, CAN_INT_F0MP);
    NVIC_EnableIRQRequest(CAN1_RX0_IRQn, 2, 0);
}

/*!
 * @brief       Queue one extended data frame
 *
 * @param       buffer: Data to send
 *
 * @param       len: Number of bytes, 1 to 8
 *
 * @retval      0 on success, 1 when no transmit mailbox is empty
 */
static uint32_t CAN_Transfer(const uint8_t* buffer, uint8_t len)
{
    CAN_TxMessage_T txHeader;
    uint8_t i;
    uint8_t mailbox;

#if defined(IS_FIRST_BOARD)
    txHeader.extID = CAN_BOARD1_EXT_ID;
#else
    txHeader.extID = CAN_BOARD2_EXT_ID;
#endif
    txHeader.stdID = 0x00;
    txHeader.remoteTxReq = CAN_RTXR_DATA;
    txHeader.typeID = CAN_TYPEID_EXT;
    txHeader.dataLengthCode = len;

    for (i = 0U; i < len; i++)
    {
        txHeader.data[i] = buffer[i];
    }

    mailbox = CAN_TxMessage(CAN1, &txHeader);
    return (mailbox > CAN_TX_MAILBIX_2) ? 1U : 0U;
}

/*!
 * @brief       CAN1 FIFO0 message pending interrupt
 *
 * @param       None
 *
 * @retval      None
 */
void CAN1_RX0_IRQHandler(void)
{
    CAN_RxMessage_T rxHeader;
    uint8_t i;

    if (CAN_PendingMessage(CAN1, CAN_RX_FIFO_0) == 0U)
    {
        return;
    }

    if (rxFlag == 0U)
    {
        CAN_RxMessage(CAN1, CAN_RX_FIFO_0, &rxHeader);
        for (i = 0U; i < 8U; i++)
        {
            rxData[i] = rxHeader.data[i];
        }
        rxFlag = 1U;
    }
    else
    {
        CAN_ReleaseFIFO(CAN1, CAN_RX_FIFO_0);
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

/**@} end of group CAN_Normal_Functions */
/**@} end of group CAN_Normal */
/**@} end of group Examples */
