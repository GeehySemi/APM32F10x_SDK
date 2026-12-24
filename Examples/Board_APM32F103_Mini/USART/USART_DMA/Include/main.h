/*!
 * @file        main.h
 *
 * @brief       Application definitions for USART_DMA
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
#include "apm32f10x.h"  /* Device definitions */
#include "apm32f10x_rcm.h"  /* Peripheral clocks */
#include "apm32f10x_gpio.h"  /* GPIO configuration */
#include "apm32f10x_usart.h"  /* USART interface */
#include "apm32f10x_misc.h"  /* Interrupt configuration */
#include "Board.h"  /* Board support */
#include "apm32f10x_dma.h"  /* DMA transfers */

/** @addtogroup Examples
  @{
*/

/** @addtogroup USART_DMA
  @{
*/

/** @defgroup USART_DMA_Macros Macros
  @{
*/
/* Heartbeat message */
#define HB_STR  "Hello UART1!\r\n"

/* Heartbeat length without the terminating NUL */
#define HB_LEN  ((uint16_t)(sizeof(HB_STR) - 1U))

/* Circular receive buffer size */
#define RX_BUF_SIZE  64

/* Maximum DMA transmit block size */
#define TX_BUF_SIZE  64

/* Echo FIFO storage size */
#define ECHO_BUF_SIZE  256

/**@} end of group USART_DMA_Macros */

/** @defgroup USART_DMA_Variables Variables
  @{
*/

extern volatile uint8_t g_heartbeat;

/**@} end of group USART_DMA_Variables */

/** @defgroup USART_DMA_Functions Functions
  @{
*/

/*!
 * @brief       Configure USART1 and DMA
 * @param       None
 * @retval      None
 */
void UART_DrvInit(void);

/*!
 * @brief       Send data in bounded DMA blocks
 * @param       data: Source buffer
 * @param       len: Number of bytes
 * @retval      None
 */
void UART_Send(const uint8_t *data, uint16_t len);

/*!
 * @brief       Process queued echo data
 * @param       None
 * @retval      None
 */
void UART_Process(void);

/**@} end of group USART_DMA_Functions */
/**@} end of group USART_DMA */
/**@} end of group Examples */

#endif /* __MAIN_H */
