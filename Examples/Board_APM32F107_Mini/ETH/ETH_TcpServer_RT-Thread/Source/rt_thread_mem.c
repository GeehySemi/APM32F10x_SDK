/*!
 * @file        rt_thread_mem.c
 *
 * @brief       Compile RT-Thread mem.c under a unique object name
 *
 * IAR names the object file from the source file name only. LwIP already
 * has core/mem.c, so this wrapper keeps both files in the same project.
 */

#include "../../../../../Middlewares/RTThread/rtthread-nano-master/rt-thread/src/mem.c"
