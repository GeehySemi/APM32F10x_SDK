/*!
 * @file        freertos_timers.c
 *
 * @brief       Compile FreeRTOS timers.c under a unique object name
 *
 * IAR names the object file from the source file name only. LwIP already
 * has core/timers.c, so this wrapper keeps both files in the same project.
 */

#include "../../../../../Middlewares/FreeRTOS/FreeRTOSv202012.00/FreeRTOS/Source/timers.c"
