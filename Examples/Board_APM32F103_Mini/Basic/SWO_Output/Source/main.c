/*!
 * @file        main.c
 *
 * @brief       Main program body
 *
 * @version     V1.0.0
 *
 * @date        2026-11-17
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

/* Includes */
#include "main.h"
#include "apm32f10x_gpio.h"
#include "apm32f10x_rcm.h"
#include <stdio.h>

/** @addtogroup Examples
  @{
*/

/** @addtogroup SWO_Output
  @{
*/

/** @defgroup SWO_Output_Functions Functions
  @{
*/

void delay(uint32_t count)
{
    while (count--)
    {
    }
}

/*!
 * @brief       Main program
 *
 * @param       None
 *
 * @retval      None
 */
int main(void)
{
    uint32_t count = 0;

    SystemClockConfig();

    /* Enable AFIO clock */
    RCM_EnableAPB2PeriphClock(RCM_APB2_PERIPH_AFIO);

    /* Disable JTAG and enable SWD to release PB3 as the SWO pin */
    GPIO_ConfigPinRemap(GPIO_REMAP_SWJ_JTAGDISABLE);

    while (1)
    {
        delay(0xFFFFF);
        printf("Hello APM32F103 Mini Board! count = %d\r\n", count++);
    }
}

/*!
 * @brief       Redirect printf to SWO (ITM)
 *
 * @param       ch: character to send
 *
 * @param       f:  file pointer, unused
 *
 * @retval      The character sent
 */
int fputc(int ch, FILE *f)
{
    (void)f;
    return (int)ITM_SendChar((uint32_t)ch);
}

/**@} end of group SWO_Output_Functions */
/**@} end of group SWO_Output */
/**@} end of group Examples */
