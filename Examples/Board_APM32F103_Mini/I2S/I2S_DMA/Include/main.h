/*!
 * @file        main.h
 *
 * @brief       Application definitions for I2S_DMA
 *
 * @version     V1.0.5
 *
 * @date        2026-11-11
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
#include <string.h>
#include "Board.h"
#include "apm32f10x_dma.h"
#include "apm32f10x_fmc.h"
#include "apm32f10x_spi.h"

/** @addtogroup Examples
  @{
  */

/** @addtogroup I2S_DMA
  @{
  */

/** @defgroup I2S_DMA_Functions Functions
  @{
  */

void RCM_Configuration(void);
void GPIO_Configuration(void);

/**@} end of group I2S_DMA_Functions */
/**@} end of group I2S_DMA */
/**@} end of group Examples */

#endif
