/*!
 * @file        main.h
 *
 * @brief       Header for main.c module
 *
 * @version     V1.0.0
 *
 * @date        2026-11-09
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

/* Define to prevent recursive inclusion */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes */
#include <stdio.h>
#include "Board.h"
#include "apm32f10x_spi.h"

/** @addtogroup Examples
  @{
*/

/** @addtogroup SPI_Interrupt
  @{
*/

/** @defgroup SPI_Interrupt_Macros Macros
  @{
*/

/* Uncomment on the master board. Leave commented on the slave board. */
#define SPI_MASTER

#define DEBUG_USART             USART1

#define SPI_CS_PIN              GPIO_PIN_4
#define SPI_SCK_PIN             GPIO_PIN_5
#define SPI_MISO_PIN            GPIO_PIN_6
#define SPI_MOSI_PIN            GPIO_PIN_7
#define SPI_GPIO_PORT           GPIOA

#define BUFF_SIZE               56U
#define SLAVE_READY_DELAY       500U
#define SPI_WAIT_TIMEOUT_MS     30000U

/**@} end of group SPI_Interrupt_Macros */

/** @defgroup SPI_Interrupt_Enumerates Enumerates
  @{
*/

enum
{
    FAILED = 0,
    PASSED = 1
};

/**@} end of group SPI_Interrupt_Enumerates */

/** @defgroup SPI_Interrupt_Variables Variables
  @{
*/

extern volatile uint32_t tick;

/**@} end of group SPI_Interrupt_Variables */

/** @defgroup SPI_Interrupt_Functions Functions
  @{
*/

void SystemClockConfig(void);

/**@} end of group SPI_Interrupt_Functions */
/**@} end of group SPI_Interrupt */
/**@} end of group Examples */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
