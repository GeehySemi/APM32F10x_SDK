/*!
 * @file        main.h
 *
 * @brief       Application definitions for I2C_TwoBoards_Interrupt_Slave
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

/* Define to prevent recursive inclusion */
#ifndef __MAIN_H
#define __MAIN_H

/* Includes */
#include <stdio.h>  /* Serial printf support */
#include "Board.h"  /* Board support */
#include "apm32f10x_i2c.h"  /* I2C interface */

/** @addtogroup Examples
  @{
  */

/** @addtogroup I2C_TwoBoards_Interrupt_Slave
  @{
  */

/** @defgroup I2C_TwoBoards_Interrupt_Slave_Macros Macros
  @{
*/
/* USART used for debug output */
#define DEBUG_USART  USART1

/* Single flag wait limit */
#define I2CT_FLAG_TIMEOUT         ((uint32_t)0x1000)

/* Transfer wait limit */
#define I2CT_LONG_TIMEOUT         ((uint32_t)(10 * I2CT_FLAG_TIMEOUT))

/* Enable timeout diagnostics */
#define I2C_DEBUG_ON         1

/**@} end of group I2C_TwoBoards_Interrupt_Slave_Macros */

/** @defgroup I2C_TwoBoards_Interrupt_Slave_Enumerates Enumerates
  @{
  */

enum {FAILED, PASSED};

/**@} end of group I2C_TwoBoards_Interrupt_Slave_Enumerates*/

/** @defgroup I2C_TwoBoards_Interrupt_Slave_Functions Functions
  @{
  */

/*!
 * @brief       Wait for a software delay
 * @param       None
 * @retval      None
 */
void Delay(void);

/*!
 * @brief       Configure the debug serial port
 * @param       None
 * @retval      None
 */
void USART_Init(void);

/*!
 * @brief       Configure I2C1 communication
 * @param       None
 * @retval      None
 */
void I2C_Init(void);

/*!
 * @brief       Send a message over I2C1
 * @param       pBuffer: Source buffer
 * @param       len: Number of bytes
 * @retval      1 on success, 0 on timeout
 */
uint8_t I2C_Write(char * pBuffer, uint16_t len);

/*!
 * @brief       Handle the board key interrupt
 * @param       None
 * @retval      None
 */
void APM_MINI_PB_I2C_Isr(void);

/*!
 * @brief       Handle I2C1 receive events
 * @param       None
 * @retval      None
 */
void I2C_Isr(void);

/**@} end of group I2C_TwoBoards_Interrupt_Slave_Functions */
/**@} end of group I2C_TwoBoards_Interrupt_Slave */
/**@} end of group Examples */

#endif /* __MAIN_H */
