/*!
 * @file        main.h
 *
 * @brief       Header for main.c module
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

/* Define to prevent recursive inclusion */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes */
#include <stdio.h>
#include "Board.h"
#include "apm32f10x_can.h"

/** @addtogroup Examples
  @{
*/

/** @addtogroup CAN_Normal
  @{
*/

/** @defgroup CAN_Normal_Macros Macros
  @{
*/

/* Uncomment on the first board. Comment out on the second board. */
#define IS_FIRST_BOARD

#define DEBUG_USART             USART1

#define CAN_BOARD1_EXT_ID       0x333333U
#define CAN_BOARD2_EXT_ID       0x444444U

/**@} end of group CAN_Normal_Macros */

/** @defgroup CAN_Normal_Variables Variables
  @{
*/

extern volatile uint32_t tick;

/**@} end of group CAN_Normal_Variables */

/** @defgroup CAN_Normal_Functions Functions
  @{
*/

void SystemClockConfig(void);

/**@} end of group CAN_Normal_Functions */
/**@} end of group CAN_Normal */
/**@} end of group Examples */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
