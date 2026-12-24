/*!
 * @file        main.h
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

/* Define to prevent recursive inclusion */
#ifndef __MAIN_H
#define __MAIN_H

/* Includes */
#include "Board.h"
#include "apm32f10x.h"
#include "apm32f10x_qspi.h"
#include "apm32f10x_usart.h"
#include "apm32f10x_gpio.h"
#include "apm32f10x_rcm.h"
#include "apm32f10x_misc.h"

/** @addtogroup Examples
  @{
*/

/** @addtogroup Template
  @{
*/

void QSPI_GPIOInit(void);
void QSPI_Init(void);

void QSPI_ChipSelect(uint8_t select);
void QSPI_TxRxIsr(void);
void QSPI_Std_WriteRead(uint8_t* wBuf, uint8_t* rBuf, uint16_t len);
void QSPI_Std_Write(uint8_t* wBuf, uint16_t wLen);

uint8_t Flash_ReadSR1(void);
void FLASH_Unprotect(void);
void Flash_ReadJedecId(uint8_t* id);
void FLASH_WriteEnable(void);
void Flash_WaitBusy(void);
void FLASH_EraseSector(uint32_t addr);
void Flash_WritePage(uint32_t addr, uint8_t* wBuf, uint16_t wLen);
void Flash_Read(uint32_t addr, uint8_t* rBuf, uint16_t rLen);

#endif /* __MAIN_H */

/**@} end of group Template */
/**@} end of group Examples */
