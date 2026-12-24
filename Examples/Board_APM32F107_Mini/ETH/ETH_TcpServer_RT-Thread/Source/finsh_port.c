/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 */

#include <rthw.h>
#include <rtthread.h>
#include <rtconfig.h>
#include "apm32f10x_usart.h"

#ifndef RT_USING_FINSH
#error Please uncomment the line <#include "finsh_config.h"> in the rtconfig.h 
#endif

#ifdef RT_USING_FINSH

RT_WEAK char rt_hw_console_getchar(void)
{
    while (USART_ReadStatusFlag(USART1, USART_FLAG_RXBNE) == RESET)
    {
        rt_thread_mdelay(10);
    }

    return (char)(USART_RxData(USART1) & 0xFF);
}

#endif /* RT_USING_FINSH */

