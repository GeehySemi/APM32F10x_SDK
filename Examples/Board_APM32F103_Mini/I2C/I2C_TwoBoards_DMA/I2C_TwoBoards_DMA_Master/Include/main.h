/*!
 * @file        main.h
 *
 * @brief       Application definitions for I2C_TwoBoards_DMA_Master
 *
 * @version     V1.0.5
 *
 * @date        2026-11-09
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
#include <stdio.h>
#include "Board.h"
#include "apm32f10x_i2c.h"
#include "apm32f10x_dma.h"

/** @addtogroup Examples
  @{
  */

/** @addtogroup I2C_TwoBoards_DMA_Master
  @{
  */

/** @defgroup I2C_TwoBoards_DMA_Master_Macros Macros
  @{
*/

/* USART used for debug output */
#define DEBUG_USART                 USART1

/* 7-bit slave address 0x50, stored left-aligned as on the other I2C examples */
#define I2C_SLAVE_ADDRESS           0xA0

/* Number of bytes moved by DMA in each direction */
#define I2C_BUFFER_SIZE             50

/* Flag and transfer wait limit. 50 bytes at 100 kHz need several milliseconds. */
#define I2CT_FLAG_TIMEOUT           ((uint32_t)0xFFFFF)

/**@} end of group I2C_TwoBoards_DMA_Master_Macros */

/** @defgroup I2C_TwoBoards_DMA_Master_Functions Functions
  @{
  */

void USART_Init(void);
void I2C_Init(void);

/**@} end of group I2C_TwoBoards_DMA_Master_Functions */
/**@} end of group I2C_TwoBoards_DMA_Master */
/**@} end of group Examples */

#endif /* __MAIN_H */
