/*!
 * @file        main.h
 *
 * @brief       Application definitions for I2C_TwoBoards_DMA_Master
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

#ifndef __MAIN_H
#define __MAIN_H

#include <stdio.h>
#include "Board.h"
#include "apm32f10x_i2c.h"
#include "apm32f10x_dma.h"

#define DEBUG_USART             USART1
#define I2C_SLAVE_ADDRESS       0xA0
#define I2C_BUFFER_SIZE         50
#define I2CT_FLAG_TIMEOUT       ((uint32_t)0xFFFFF)

void USART_Init(void);
void I2C_Init(void);

#endif
