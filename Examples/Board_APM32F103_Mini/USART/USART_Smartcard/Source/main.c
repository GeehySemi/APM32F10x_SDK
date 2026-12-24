/*!
 * @file        main.c
 *
 * @brief       Main program body
 *
 * @version     V1.0.1
 *
 * @date        2026-11-12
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

/** @addtogroup USART_Smartcard
  @{
*/

/** @defgroup USART_Smartcard_Macros Macros
  @{
*/

/* printf function configs to USART1 */
#define DEBUG_USART  USART1

#define Smartcard_T0_Protocol       0x00    /* T0 PROTOCOL */
#define Smartcard_Setup_Lenght      20
#define Smartcard_Hist_Lenght       20
#define SMARTCARD_RST_LOW_MS        12
#define SMARTCARD_BYTE_TIMEOUT_MS   50

#define SC_USART                    USART3
#define SC_RST_PORT                 GPIOB
#define SC_RST_PIN                  GPIO_PIN_11

/**@} end of group USART_Smartcard_Macros */

/** @defgroup USART_Smartcard_Structures Structures
  @{
*/

/**
 * @brief    Smartcard ATR structure definition
 */
typedef  struct
{
    uint8_t TS;                           /* Bit Convention */
    uint8_t T0;                           /* High Nibble = N. of setup byte; low nibble = N. of historical byte */
    uint8_t T[Smartcard_Setup_Lenght];    /* Setup array */
    uint8_t H[Smartcard_Hist_Lenght];     /* Historical array */
    uint8_t Tlenght;                      /* Setup array dimension */
    uint8_t Hlenght;                      /* Historical array dimension */
} Smartcard_ATR_T;

/**@} end of group USART_Smartcard_Structures */

/** @defgroup USART_Smartcard_Variables Variables
  @{
*/

Smartcard_ATR_T  Smartcard_A2RStruct;

__IO uint8_t ReceivedBuffer[50] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

volatile uint32_t tick = 0;

/**@} end of group USART_Smartcard_Variables */

/** @defgroup USART_Smartcard_Functions Functions
  @{
*/

uint8_t Smartcard_decode_Answer2reset(__IO uint8_t* cardBuff);

/*!
 * @brief       Main program
 *
 * @param       None
 *
 * @retval      None
 *
 */
int main(void)
{
    USART_Config_T USART_ConfigStruct;

    /* System clocks configuration */
    SystemClockConfig();

    BOARD_LEDInit(LED2);
    BOARD_LEDInit(LED3);

    /* COM1(USART1) configured as follow:
        - BaudRate = 115200 baud
        - Word Length = 8 Bits
        - One Stop Bit
        - No parity
        - Hardware flow control disabled (RTS and CTS signals)
        - Transmit enabled
    */
    USART_ConfigStruct.baudRate = 115200;
    USART_ConfigStruct.hardwareFlow = USART_HARDWARE_FLOW_NONE;
    USART_ConfigStruct.mode = USART_MODE_TX;
    USART_ConfigStruct.parity = USART_PARITY_NONE;
    USART_ConfigStruct.stopBits = USART_STOP_BIT_1;
    USART_ConfigStruct.wordLength = USART_WORD_LEN_8B;

    BOARD_COMInit(COM1, &USART_ConfigStruct);

    SmartcardInit();

    SystemCoreClockUpdate();
    SysTick_Config(SystemCoreClock / 1000);

    printf("\r\nThis example provides a basic communication USART3 Smartcard mode.\r\n");

    if (SmartcardTest() == SUCCESS)
    {
        BOARD_LEDOn(LED3);
        printf(">> Read Smartcard ATR response passed.\r\n");
    }
    else
    {
        BOARD_LEDOff(LED3);
        printf(">> Read Smartcard ATR response failed.\r\n");
    }

    while (1)
    {
        Delay();
        BOARD_LEDToggle(LED2);
    }
}

/*!
 * @brief       Delay
 *
 * @param       None
 *
 * @retval      None
 *
 */
void Delay(void)
{
    tick = 0;

    while (tick < 500);
}

/*!
 * @brief       USART3 Smartcard mode initializes functions
 *
 * @param       None
 *
 * @retval      None
 *
 */
void SmartcardInit(void)
{
    GPIO_Config_T GPIO_ConfigStruct;
    USART_Config_T USART_ConfigStruct;
    USART_ClockConfig_T USART_ClockConfigStruct;

    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_GPIOB | RCM_APB2_PERIPH_AFIO);
    RCM_EnableAPB1PeriphClock(RCM_APB1_PERIPH_USART3);

    /*
       PB10 (USART3_TX, AF_OD) ---> Smartcard IO (C7), external pull-up recommended
       PB11 (GPIO PP)          ---> Smartcard RST (C2)
       PB12 (USART3_CK, AF_PP) ---> Smartcard CK (C3)
       SCEN connects RX to the TX pad; do not configure USART3_RX.
    */

    /* CK */
    GPIO_ConfigStruct.pin = GPIO_PIN_12;
    GPIO_ConfigStruct.speed = GPIO_SPEED_50MHz;
    GPIO_ConfigStruct.mode = GPIO_MODE_AF_PP;
    GPIO_Config(GPIOB, &GPIO_ConfigStruct);

    /* IO / TX */
    GPIO_ConfigStruct.pin = GPIO_PIN_10;
    GPIO_ConfigStruct.mode = GPIO_MODE_AF_OD;
    GPIO_Config(GPIOB, &GPIO_ConfigStruct);

    /* RST, hold low until cold reset in SmartcardTest() */
    GPIO_ConfigStruct.pin = SC_RST_PIN;
    GPIO_ConfigStruct.mode = GPIO_MODE_OUT_PP;
    GPIO_Config(SC_RST_PORT, &GPIO_ConfigStruct);
    GPIO_ResetBit(SC_RST_PORT, SC_RST_PIN);

    NVIC_ConfigPriorityGroup(NVIC_PRIORITY_GROUP_1);
    NVIC_EnableIRQRequest(USART3_IRQn, 1, 0);

    /* CK = PCLK1 / (2 * PSC) = 36MHz / 10 = 3.6MHz; baud = CK / 372 ≈ 9677 */
    USART_ConfigPrescaler(USART3, 0x05);
    USART_ConfigGuardTime(USART3, 16);

    USART_ClockConfigStruct.clock = USART_CLKEN_ENABLE;
    USART_ClockConfigStruct.polarity = USART_CLKPOL_LOW;
    USART_ClockConfigStruct.phase = USART_CLKPHA_1EDGE;
    USART_ClockConfigStruct.lastBit = USART_LBCP_ENABLE;
    USART_ConfigClock(USART3, &USART_ClockConfigStruct);

    USART_ConfigStruct.baudRate = 9677;
    USART_ConfigStruct.wordLength = USART_WORD_LEN_9B;
    USART_ConfigStruct.stopBits = USART_STOP_BIT_1_5;
    USART_ConfigStruct.parity = USART_PARITY_EVEN;
    USART_ConfigStruct.mode = USART_MODE_TX_RX;
    USART_ConfigStruct.hardwareFlow = USART_HARDWARE_FLOW_NONE;
    USART_Config(USART3, &USART_ConfigStruct);

    /* F1: enable USART first, then Smartcard NACK/SCEN */
    USART_Enable(USART3);
    USART_EnableSmartCardNACK(USART3);
    USART_EnableSmartCard(USART3);

    USART_EnableInterrupt(USART3, USART_INT_PE);
}

/*!
 * @brief       Test the inserted card is ISO7816-3 T=0
 *
 * @param       None
 *
 * @retval      SUCCESS / ERROR
 *
 */
uint32_t SmartcardTest(void)
{
    uint32_t Counter = 0;
    uint32_t got = 0;
    uint16_t i;

    /* Keep PE IRQ from consuming ATR bytes */
    NVIC_DisableIRQRequest(USART3_IRQn);
    USART_DisableInterrupt(USART3, USART_INT_PE);

    (void)USART3->STS;
    (void)USART_RxData(USART3);

    /* Cold reset: RST low >= 40000 CLK, then release */
    GPIO_ResetBit(SC_RST_PORT, SC_RST_PIN);
    tick = 0;
    while (tick < SMARTCARD_RST_LOW_MS);

    GPIO_SetBit(SC_RST_PORT, SC_RST_PIN);

    for (i = 0; i < 40; i++)
    {
        tick = 0;
        while ((USART_ReadStatusFlag(USART3, USART_FLAG_RXBNE) == RESET) \
               && (tick < SMARTCARD_BYTE_TIMEOUT_MS))
        {
        }

        if (tick >= SMARTCARD_BYTE_TIMEOUT_MS)
        {
            break;
        }

        ReceivedBuffer[i] = (uint8_t)USART_RxData(USART3);
        got = (uint32_t)i + 1U;
    }

    USART_EnableInterrupt(USART3, USART_INT_PE);
    NVIC_EnableIRQRequest(USART3_IRQn, 1, 0);

    if (got == 0U)
    {
        return ERROR;
    }

    for (i = 0; i < 40; i++)
    {
        if (ReceivedBuffer[i] == 0)
        {
            Counter++;
        }
    }

    if (Counter == 40)
    {
        return ERROR;
    }

    if (Smartcard_decode_Answer2reset(ReceivedBuffer) == Smartcard_T0_Protocol)
    {
        return SUCCESS;
    }

    return ERROR;
}

/*!
 * @brief       Decode the Card ATR Response.
 *
 * @param       cardBuff: pointer to the buffer containing the Card ATR.
 *
 * @retval      Card protocol (0 = T=0 when TD is absent)
 *
 */
uint8_t Smartcard_decode_Answer2reset(__IO uint8_t* cardBuff)
{
    uint32_t i;
    uint32_t idx = 2;
    uint8_t y;
    uint8_t protocol = 0;
    uint8_t tdPresent;

    Smartcard_A2RStruct.TS = 0;
    Smartcard_A2RStruct.T0 = 0;

    for (i = 0; i < Smartcard_Setup_Lenght; i++)
    {
        Smartcard_A2RStruct.T[i] = 0;
    }

    for (i = 0; i < Smartcard_Hist_Lenght; i++)
    {
        Smartcard_A2RStruct.H[i] = 0;
    }

    Smartcard_A2RStruct.Tlenght = 0;
    Smartcard_A2RStruct.Hlenght = 0;

    Smartcard_A2RStruct.TS = cardBuff[0];
    Smartcard_A2RStruct.T0 = cardBuff[1];
    Smartcard_A2RStruct.Hlenght = Smartcard_A2RStruct.T0 & 0x0F;

    y = (uint8_t)((Smartcard_A2RStruct.T0 >> 4) & 0x0F);
    tdPresent = (uint8_t)((y & 0x08U) != 0U);

    do
    {
        if ((y & 0x01U) != 0U)
        {
            Smartcard_A2RStruct.T[Smartcard_A2RStruct.Tlenght++] = cardBuff[idx++];
        }
        if ((y & 0x02U) != 0U)
        {
            Smartcard_A2RStruct.T[Smartcard_A2RStruct.Tlenght++] = cardBuff[idx++];
        }
        if ((y & 0x04U) != 0U)
        {
            Smartcard_A2RStruct.T[Smartcard_A2RStruct.Tlenght++] = cardBuff[idx++];
        }
        if ((y & 0x08U) != 0U)
        {
            uint8_t td = cardBuff[idx++];
            Smartcard_A2RStruct.T[Smartcard_A2RStruct.Tlenght++] = td;
            protocol = (uint8_t)(td & 0x0F);
            y = (uint8_t)((td >> 4) & 0x0F);
            tdPresent = (uint8_t)((y & 0x08U) != 0U);
        }
        else
        {
            tdPresent = 0;
        }
    } while (tdPresent != 0U);

    for (i = 0; i < Smartcard_A2RStruct.Hlenght; i++)
    {
        Smartcard_A2RStruct.H[i] = cardBuff[idx + i];
    }

    return protocol;
}

/*!
 * @brief       This function handles Smartcard USART global interrupt request.
 *
 * @param       None
 *
 * @retval      None
 *
 */
void SmartcardIRQHandler(void)
{
    if (USART_ReadIntFlag(USART3, USART_INT_PE) != RESET)
    {
        USART_EnableInterrupt(USART3, USART_INT_RXBNE);
        USART_RxData(USART3);
    }

    if (USART_ReadIntFlag(USART3, USART_INT_RXBNE) != RESET)
    {
        USART_DisableInterrupt(USART3, USART_INT_RXBNE);
        USART_RxData(USART3);
    }
}

#if defined (__CC_ARM) || defined (__ICCARM__) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))

/*!
* @brief       Redirect C Library function printf to serial port.
*
* @param       ch:  The characters that need to be send.
*
* @param       *f:  pointer to a FILE that can recording all information
*              needed to control a stream
*
* @retval      The characters that need to be send.
*
*/
int fputc(int ch, FILE* f)
{
    USART_TxData(DEBUG_USART, (uint8_t)ch);

    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET);

    return (ch);
}

#elif defined (__GNUC__)

/*!
* @brief       Redirect C Library function printf to serial port.
*
* @param       ch:  The characters that need to be send.
*
* @retval      The characters that need to be send.
*
*/
int __io_putchar(int ch)
{
    USART_TxData(DEBUG_USART, ch);

    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET);

    return ch;
}

/*!
* @brief       Redirect C Library function printf to serial port.
*
* @param       file:  Meaningless in this function.
*
* @param       *ptr:  Buffer pointer for data to be sent.
*
* @param       len:  Length of data to be sent.
*
* @retval      The characters that need to be send.
*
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

/**@} end of group USART_Smartcard_Functions */
/**@} end of group USART_Smartcard */
/**@} end of group Examples */
