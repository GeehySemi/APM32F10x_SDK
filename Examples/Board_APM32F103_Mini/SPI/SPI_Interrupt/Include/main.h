/*!
 * @file        main.h
 *
 * @brief       Application definitions for SPI_INTERRUPT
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
#include "apm32f10x_spi.h"  /* SPI interface */
#include "apm32f10x_usart.h"  /* USART interface */
#include "apm32f10x_misc.h"  /* Interrupt configuration */
#include "Board.h"  /* Board support */

/** @addtogroup Examples
  @{
*/

/** @addtogroup SPI_INTERRUPT SPI FullDuplex
  @{
*/

/** @defgroup SPI_INTERRUPT_Macros Macros
  @{
*/
/* Number of transfer bytes */
#define DATA_BUF_SIZE    30

/* Maximum wait iterations */
#define XFER_TIMEOUT     0xFFFFFFUL

/**@} end of group SPI_INTERRUPT_Macros */

/** @defgroup SPI_INTERRUPT_Enumerates Enumerates
  @{
*/

enum {FAILED, PASSED};

/**@} end of group SPI_INTERRUPT_Enumerates */

/** @defgroup SPI_INTERRUPT_Functions Functions
  @{
*/

/*!
 * @brief       Configure the SPI1 slave
 * @param       None
 * @retval      None
 */
void SPI_FullDuplex_Init(void);

/*!
 * @brief       Configure synchronous USART1
 * @param       None
 * @retval      None
 */
void USART_FullDuplex_Init(void);

/*!
 * @brief       Wait for a software delay
 * @param       count: Delay iterations
 * @retval      None
 */
void Delay(uint32_t count);

/*!
 * @brief       Compare two byte buffers
 * @param       buf1: First buffer
 * @param       buf2: Second buffer
 * @param       size: Number of bytes
 * @retval      PASSED if equal, otherwise FAILED
 */
uint8_t BufferCompare(uint8_t* buf1, uint8_t* buf2, uint8_t size);

/**@} end of group SPI_INTERRUPT_Functions */
/**@} end of group SPI_INTERRUPT */
/**@} end of group Examples */

#endif /* __MAIN_H */
