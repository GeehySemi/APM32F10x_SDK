/*!
 * @file        main.c
 *
 * @brief       Main program body
 *
 * @version     V1.0.3
 *
 * @date        2022-12-01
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
#include <stdio.h>

/** @addtogroup Examples
  @{
  */

/** @addtogroup QSPI_ReadWriteDMA
  @{
  */
#define DEBUG_USART  USART1

/** Set CS pin high level */
#define QSPI_CS_HIGH    GPIO_SetBit(GPIOD, GPIO_PIN_12)
/** Set CS pin low level */
#define QSPI_CS_LOW     GPIO_ResetBit(GPIOD, GPIO_PIN_12)

/*
 * DW SSI DMA registers sit between ICF (0x48) and DATA (0x60).
 * The device header leaves that gap reserved.
 */
#define QSPI_DMACTRL        (*(__IO uint32_t*)(QSPI_BASE + 0x4CU))
#define QSPI_DMATDL         (*(__IO uint32_t*)(QSPI_BASE + 0x50U))
#define QSPI_DMARDL         (*(__IO uint32_t*)(QSPI_BASE + 0x54U))
#define QSPI_DMA_RDMAEN     ((uint32_t)0x00000001)
#define QSPI_DMA_TDMAEN     ((uint32_t)0x00000002)

/* QSPI_RX is DMA1 channel 4. QSPI_TX is DMA1 channel 5. */
#define QSPI_DMA_RX_CH      DMA1_Channel4
#define QSPI_DMA_TX_CH      DMA1_Channel5

/* Command + 3 address bytes + 16 payload bytes. */
#define QSPI_XFER_MAX       20U

/** @defgroup QSPI_ReadWriteDMA_Functions
  @{
  */

/* One 32-bit DATA access is one 8-bit frame. The byte is in bits [7:0]. */
static uint32_t qspiDmaTx[QSPI_XFER_MAX];
static volatile uint32_t qspiDmaRx[QSPI_XFER_MAX];

static void QSPI_DmaFail(void);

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
    uint8_t i;
    uint8_t compareOk;
    uint8_t jedecId[3];
    uint8_t wBuf[16];
    uint8_t rBuf[16];

    /* System clocks configuration */
    SystemClockConfig();

    /* USART config */
    USART_Config_T USART_ConfigStruct;
    USART_ConfigStruct.baudRate = 115200;
    USART_ConfigStruct.hardwareFlow = USART_HARDWARE_FLOW_NONE;
    USART_ConfigStruct.mode = USART_MODE_TX;
    USART_ConfigStruct.parity = USART_PARITY_NONE;
    USART_ConfigStruct.stopBits = USART_STOP_BIT_1;
    USART_ConfigStruct.wordLength = USART_WORD_LEN_8B;

    BOARD_COMInit(COM1, &USART_ConfigStruct);

    BOARD_LEDInit(LED2);
    BOARD_LEDInit(LED3);
    BOARD_LEDOff(LED2);
    BOARD_LEDOff(LED3);

    QSPI_Init();

    Flash_ReadJedecId(jedecId);
    if((jedecId[0] != 0xEF) || (jedecId[1] != 0x40) || (jedecId[2] != 0x17))
    {
        printf("fail\r\n");
        while(1)
        {
        }
    }

    /* Whole-chip protect blocks erase and program. Clear it only when set. */
    if(Flash_ReadSR1() & 0xFC)
    {
        FLASH_Unprotect();
    }

    for(i = 0; i < 16; i++)
    {
        wBuf[i] = i;
    }

    FLASH_EraseSector(0x000000);
    Flash_WritePage(0x000000, wBuf, 16);
    Flash_Read(0x000000, rBuf, 16);

    compareOk = 1;
    for(i = 0; i < 16; i++)
    {
        if(rBuf[i] != wBuf[i])
        {
            compareOk = 0;
            break;
        }
    }

    printf("Read data:");
    for(i = 0; i < 16; i++)
    {
        printf(" %02X", rBuf[i]);
    }
    printf("\r\n");

    if(compareOk)
    {
        printf("pass\r\n");
        BOARD_LEDOn(LED2);
    }
    else
    {
        printf("fail\r\n");
    }

    while(1)
    {
    }
}

/*!
 * @brief       Stop DMA and report a failed transfer
 *
 * @param       None
 *
 * @retval      None
 *
 * @note
 */
static void QSPI_DmaFail(void)
{
    QSPI_CS_HIGH;
    QSPI_DMACTRL = 0U;
    DMA_Disable(QSPI_DMA_RX_CH);
    DMA_Disable(QSPI_DMA_TX_CH);

    printf("fail\r\n");
    while(1)
    {
    }
}

/*!
 * @brief       QSPI GPIO
 *
 * @param       None
 *
 * @retval      None
 *
 * @note
 */
void QSPI_GPIOInit(void)
{
    GPIO_Config_T GPIO_ConfigStruct;

    RCM_EnableAPB2PeriphClock((RCM_APB2_PERIPH_T)(RCM_APB2_PERIPH_AFIO |
                            RCM_APB2_PERIPH_GPIOD | RCM_APB2_PERIPH_GPIOB));

    GPIO_ConfigPinRemap(GPIO_FULL_REMAP_USART3);

    GPIO_ConfigStruct.mode = GPIO_MODE_AF_PP;
    GPIO_ConfigStruct.speed = GPIO_SPEED_50MHz;
    GPIO_ConfigStruct.pin = GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    GPIO_Config(GPIOB, &GPIO_ConfigStruct);

    GPIO_ConfigStruct.pin = GPIO_PIN_8  | GPIO_PIN_10;
    GPIO_Config(GPIOD, &GPIO_ConfigStruct);

    GPIO_ConfigStruct.mode = GPIO_MODE_OUT_PP;
    GPIO_ConfigStruct.pin = GPIO_PIN_12;
    GPIO_Config(GPIOD, &GPIO_ConfigStruct);

    GPIO_SetBit(GPIOD, GPIO_PIN_12);
}

/*!
 * @brief       QSPI initialization
 *
 * @param       None
 *
 * @retval      None
 *
 * @note
 */
void QSPI_Init(void)
{
    QSPI_Config_T configStruct;

    RCM_EnableAHBPeriphClock(RCM_AHB_PERIPH_QSPI | RCM_AHB_PERIPH_DMA1);

    QSPI_GPIOInit();

    QSPI_Reset();
    QSPI_OpenIO();

    configStruct.selectSlaveToggle = QSPI_SST_DISABLE;
    configStruct.clockDiv = 8;
    configStruct.clockPhase = QSPI_CLKPHA_1EDGE;
    configStruct.clockPolarity = QSPI_CLKPOL_LOW;
    configStruct.dataFrameSize = QSPI_DFS_8BIT;
    configStruct.frameFormat = QSPI_FRF_STANDARD;
    QSPI_Config(&configStruct);

    QSPI_ConfigTxFifoThreshold(0);
    QSPI_ConfigRxFifoThreshold(1);
    QSPI_EnableClockStretch();
    QSPI_EnableSlave();
    QSPI_DisableInterrupt(QSPI_INT_TFE | QSPI_INT_TFO | QSPI_INT_RFU |
                          QSPI_INT_RFO | QSPI_INT_RFF | QSPI_INT_MST);
}

/**
 * @brief   Flash command
 */
enum
{
    FLASH_CMD_READ_DATA     = 0X03,
    FLASH_CMD_WRITE_ENABLE  = 0X06,
    FLASH_CMD_READ_SR1      = 0X05,
    FLASH_CMD_WRITE_SR1     = 0X01,
    FLASH_CMD_JEDEC_ID      = 0X9F,
    FLASH_CMD_PAGE_PROGRAM  = 0X02,
    FLASH_CMD_SECTOR_ERASE  = 0X20,
};

/*!
 * @brief       Chip select
 *
 * @param       select: Chip select.
 *                      0: CS pin high; 1: CS pin low
 * @retval      None
 *
 * @note
 */
void QSPI_ChipSelect(uint8_t select)
{
    if(select)
    {
        GPIO_ResetBit(GPIOD, GPIO_PIN_12);
    }
    else
    {
        GPIO_SetBit(GPIOD, GPIO_PIN_12);
    }
}

/*!
 * @brief       Write and read data in standard mode through DMA.
 *              The caller holds CS. Completion is polled, not interrupted.
 *
 * @param       wBuf: Data buffer to be writed
 *
 * @param       rBuf: Data buffer to be read. NULL discards the received bytes.
 *
 * @param       len:  Data length, 1..QSPI_XFER_MAX
 *
 * @retval      None
 *
 * @note        Each frame is one right-aligned 32-bit DATA access.
 */
void QSPI_Std_WriteRead(uint8_t* wBuf, uint8_t* rBuf, uint16_t len)
{
    DMA_Config_T dmaConfig;
    uint16_t i;
    uint32_t guard;
    uint8_t txDone;
    uint8_t rxDone;
    uint8_t txErr;
    uint8_t rxErr;

    if((len == 0U) || (len > QSPI_XFER_MAX))
    {
        QSPI_DmaFail();
    }

    for(i = 0; i < len; i++)
    {
        qspiDmaTx[i] = wBuf[i];
    }

    QSPI_DMACTRL = 0U;
    DMA_Disable(QSPI_DMA_RX_CH);
    DMA_Disable(QSPI_DMA_TX_CH);
    QSPI_Disable();

    QSPI_ConfigFrameFormat(QSPI_FRF_STANDARD);
    QSPI_ConfigTansMode(QSPI_TRANS_MODE_TX_RX);
    QSPI_ConfigFrameNum((uint16_t)(len - 1U));
    /* TX request while the FIFO holds 4 frames or fewer. RX request from the first byte. */
    QSPI_DMATDL = 4U;
    QSPI_DMARDL = 0U;

    DMA_Reset(QSPI_DMA_RX_CH);
    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&QSPI->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)qspiDmaRx;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_SRC;
    dmaConfig.bufferSize = len;
    dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
    dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
    dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_WORD;
    dmaConfig.memoryDataSize = DMA_MEMORY_DATA_SIZE_WORD;
    dmaConfig.loopMode = DMA_MODE_NORMAL;
    dmaConfig.priority = DMA_PRIORITY_VERYHIGH;
    dmaConfig.M2M = DMA_M2MEN_DISABLE;
    DMA_Config(QSPI_DMA_RX_CH, &dmaConfig);

    DMA_Reset(QSPI_DMA_TX_CH);
    DMA_ConfigStructInit(&dmaConfig);
    dmaConfig.peripheralBaseAddr = (uint32_t)&QSPI->DATA;
    dmaConfig.memoryBaseAddr = (uint32_t)qspiDmaTx;
    dmaConfig.dir = DMA_DIR_PERIPHERAL_DST;
    dmaConfig.bufferSize = len;
    dmaConfig.peripheralInc = DMA_PERIPHERAL_INC_DISABLE;
    dmaConfig.memoryInc = DMA_MEMORY_INC_ENABLE;
    dmaConfig.peripheralDataSize = DMA_PERIPHERAL_DATA_SIZE_WORD;
    dmaConfig.memoryDataSize = DMA_MEMORY_DATA_SIZE_WORD;
    dmaConfig.loopMode = DMA_MODE_NORMAL;
    dmaConfig.priority = DMA_PRIORITY_HIGH;
    dmaConfig.M2M = DMA_M2MEN_DISABLE;
    DMA_Config(QSPI_DMA_TX_CH, &dmaConfig);

    DMA_ClearStatusFlag(DMA1_FLAG_TC4 | DMA1_FLAG_HT4 | DMA1_FLAG_TERR4 |
                        DMA1_FLAG_TC5 | DMA1_FLAG_HT5 | DMA1_FLAG_TERR5);

    QSPI_DMACTRL = QSPI_DMA_RDMAEN | QSPI_DMA_TDMAEN;
    QSPI_Enable();
    DMA_Enable(QSPI_DMA_RX_CH);
    DMA_Enable(QSPI_DMA_TX_CH);
    QSPI_DMACTRL = QSPI_DMA_RDMAEN | QSPI_DMA_TDMAEN;

    guard = 0x200000U;
    while(1)
    {
        txDone = (uint8_t)(DMA_ReadStatusFlag(DMA1_FLAG_TC5) == SET);
        rxDone = (uint8_t)(DMA_ReadStatusFlag(DMA1_FLAG_TC4) == SET);
        txErr = (uint8_t)(DMA_ReadStatusFlag(DMA1_FLAG_TERR5) == SET);
        rxErr = (uint8_t)(DMA_ReadStatusFlag(DMA1_FLAG_TERR4) == SET);

        if((txErr != 0U) || (rxErr != 0U))
        {
            QSPI_DmaFail();
        }
        if((txDone != 0U) && (rxDone != 0U))
        {
            break;
        }
        if(guard == 0U)
        {
            QSPI_DmaFail();
        }
        guard--;
    }

    guard = 0xFFFFU;
    while(QSPI_ReadStatusFlag(QSPI_FLAG_BUSY) == SET)
    {
        if(guard == 0U)
        {
            QSPI_DmaFail();
        }
        guard--;
    }

    QSPI_DMACTRL = 0U;
    DMA_Disable(QSPI_DMA_RX_CH);
    DMA_Disable(QSPI_DMA_TX_CH);

    if(rBuf != 0)
    {
        for(i = 0; i < len; i++)
        {
            uint32_t raw;

            raw = qspiDmaRx[i];
            rBuf[i] = (uint8_t)raw;
        }
    }
}

/*!
 * @brief       Write data in standard mode. Received bytes are discarded.
 *
 * @param       wBuf:   Data buffer
 *
 * @param       wLen:   Data length
 *
 * @retval      None
 *
 * @note
 */
void QSPI_Std_Write(uint8_t* wBuf, uint16_t wLen)
{
    QSPI_CS_LOW;
    QSPI_Std_WriteRead(wBuf, 0, wLen);
    QSPI_CS_HIGH;
}

/*!
 * @brief       Read Status register 1
 *
 * @param       None
 *
 * @retval      Status register 1 value
 *
 * @note
 */
uint8_t Flash_ReadSR1(void)
{
    uint8_t wBuf[2];
    uint8_t rBuf[2];

    wBuf[0] = FLASH_CMD_READ_SR1;
    wBuf[1] = 0xFF;

    QSPI_ChipSelect(1);
    QSPI_Std_WriteRead(wBuf, rBuf, 2);
    QSPI_ChipSelect(0);

    return rBuf[1];
}

/*!
 * @brief       Clear block protection. Write SR1 only, so SR2 (QE) stays unchanged.
 *              PB15 is /WP and is driven high for this command, then restored.
 *
 * @param       None
 *
 * @retval      None
 *
 * @note
 */
void FLASH_Unprotect(void)
{
    GPIO_Config_T gpioConfig;
    uint8_t dat[2];
    uint8_t rx[2];

    gpioConfig.mode = GPIO_MODE_OUT_PP;
    gpioConfig.speed = GPIO_SPEED_50MHz;
    gpioConfig.pin = GPIO_PIN_15;
    GPIO_Config(GPIOB, &gpioConfig);
    GPIO_SetBit(GPIOB, GPIO_PIN_15);

    FLASH_WriteEnable();

    dat[0] = FLASH_CMD_WRITE_SR1;
    dat[1] = 0x00;

    QSPI_ChipSelect(1);
    QSPI_Std_WriteRead(dat, rx, 2);
    QSPI_ChipSelect(0);

    Flash_WaitBusy();

    gpioConfig.mode = GPIO_MODE_AF_PP;
    GPIO_Config(GPIOB, &gpioConfig);
}

/*!
 * @brief       Read JEDEC ID
 *
 * @param       id: ID buffer, 3 bytes
 *
 * @retval      None
 *
 * @note
 */
void Flash_ReadJedecId(uint8_t* id)
{
    uint8_t wBuf[4];
    uint8_t rBuf[4];

    wBuf[0] = FLASH_CMD_JEDEC_ID;
    wBuf[1] = 0XFF;
    wBuf[2] = 0XFF;
    wBuf[3] = 0XFF;

    QSPI_ChipSelect(1);
    QSPI_Std_WriteRead(wBuf, rBuf, 4);
    QSPI_ChipSelect(0);

    id[0] = rBuf[1];
    id[1] = rBuf[2];
    id[2] = rBuf[3];
}

/*!
 * @brief       Write enable
 *
 * @param       None
 *
 * @retval      None
 *
 * @note
 */
void FLASH_WriteEnable(void)
{
    uint8_t cmd = FLASH_CMD_WRITE_ENABLE;
    uint8_t ret;

    while(1)
    {
        QSPI_Std_Write(&cmd, 1);

        ret = Flash_ReadSR1();

        if(ret & 0x02)
            break;
    }
}

/*!
 * @brief       Wait busy
 *
 * @param       None
 *
 * @retval      None
 *
 * @note
 */
void Flash_WaitBusy(void)
{
    while(Flash_ReadSR1() & 0x01)
        ;
}

/*!
 * @brief       Erase sector
 *
 * @param       addr
 *
 * @retval      None
 *
 * @note
 */
void FLASH_EraseSector(uint32_t addr)
{
    uint8_t dat[4];

    FLASH_WriteEnable();
    Flash_WaitBusy();

    dat[0] = FLASH_CMD_SECTOR_ERASE;
    dat[1] = (addr >> 16) & 0xff;
    dat[2] = (addr >> 8) & 0xff;
    dat[3] = addr & 0xff;

    QSPI_Std_Write(dat, 4);

    Flash_WaitBusy();
}

/*!
 * @brief       Write page
 *
 * @param       addr:   Flash address
 *
 * @param       wBuf:   Write Buffer
 *
 * @param       wLen:   Buffer length
 *
 * @retval      None
 *
 * @note
 */
void Flash_WritePage(uint32_t addr, uint8_t* wBuf, uint16_t wLen)
{
    uint16_t i;
    uint8_t dat[20];
    uint8_t rxBuf[20];

    FLASH_WriteEnable();

    dat[0] = FLASH_CMD_PAGE_PROGRAM;
    dat[1] = (addr >> 16) & 0xff;
    dat[2] = (addr >> 8) & 0xff;
    dat[3] = addr & 0xff;

    for(i = 0; i < wLen; i++)
    {
        dat[4 + i] = wBuf[i];
    }

    QSPI_ChipSelect(1);
    QSPI_Std_WriteRead(dat, rxBuf, (uint16_t)(wLen + 4));
    QSPI_ChipSelect(0);

    Flash_WaitBusy();
}

/*!
 * @brief       Read array
 *
 * @param       addr: Flash address
 *
 * @param       rBuf: Read buffer
 *
 * @param       rLen: Read data length
 *
 * @retval      None
 *
 * @note
 */
void Flash_Read(uint32_t addr, uint8_t* rBuf, uint16_t rLen)
{
    uint16_t i;
    uint8_t wBuf[20];
    uint8_t rxBuf[20];

    wBuf[0] = FLASH_CMD_READ_DATA;
    wBuf[1] = (uint8_t)(addr >> 16);
    wBuf[2] = (uint8_t)(addr >> 8);
    wBuf[3] = (uint8_t)addr;

    for(i = 0; i < rLen; i++)
    {
        wBuf[4 + i] = 0XFF;
    }

    QSPI_ChipSelect(1);
    QSPI_Std_WriteRead(wBuf, rxBuf, (uint16_t)(rLen + 4));
    QSPI_ChipSelect(0);

    for(i = 0; i < rLen; i++)
    {
        rBuf[i] = rxBuf[4 + i];
    }
}

#if defined (__CC_ARM) || defined (__ICCARM__) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))

/*!
* @brief       Redirect C Library function printf to serial port.
*              After Redirection, you can use printf function.
*
* @param       ch:  The characters that need to be send.
*
* @param       *f:  pointer to a FILE that can recording all information
*              needed to control a stream
*
* @retval      The characters that need to be send.
*
* @note
*/
int fputc(int ch, FILE* f)
{
    /* send a byte of data to the serial port */
    USART_TxData(DEBUG_USART, (uint8_t)ch);

    /* wait for the data to be send */
    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET);

    return (ch);
}

#elif defined (__GNUC__)

/*!
* @brief       Redirect C Library function printf to serial port.
*              After Redirection, you can use printf function.
*
* @param       ch:  The characters that need to be send.
*
* @retval      The characters that need to be send.
*
* @note
*/
int __io_putchar(int ch)
{
    /* send a byte of data to the serial port */
    USART_TxData(DEBUG_USART, ch);

    /* wait for the data to be send */
    while (USART_ReadStatusFlag(DEBUG_USART, USART_FLAG_TXBE) == RESET);

    return ch;
}

/*!
* @brief       Redirect C Library function printf to serial port.
*              After Redirection, you can use printf function.
*
* @param       file:  Meaningless in this function.
*
* @param       *ptr:  Buffer pointer for data to be sent.
*
* @param       len:  Length of data to be sent.
*
* @retval      The characters that need to be send.
*
* @note
*/
int _write(int file, char* ptr, int len)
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

/**@} end of group QSPI_ReadWriteDMA_Functions */
/**@} end of group QSPI_ReadWriteDMA */
/**@} end of group Examples */
