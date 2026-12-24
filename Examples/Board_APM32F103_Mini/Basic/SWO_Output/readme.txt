/*!
 * @file        readme.txt
 *
 * @brief       This file is routine instruction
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

&par Example Description

This example shows how to output debug information by SWO (ITM).
The program disables JTAG and keeps SWD, then redirects printf to ITM.
You can check the data in the IDE Debug (printf) Viewer.

  - SWO pin: PB3 (JTDO / TRACESWO)
  - JTAG-DP Disabled and SW-DP Enabled
  - printf redirected to ITM_SendChar
  - Connect a debugger that supports SWO in SWD mode
  - Enable SWO/ITM trace in the IDE debug settings
  - Set the Core Clock to 72 MHz

&par Directory contents

  - Template/SWO_Output/Source/apm32f10x_int.c    Interrupt handlers
  - Template/SWO_Output/Source/main.c             Main program

&par IDE environment

  - MDK-ARM V5.36
  - EWARM V8.50.5.26295

&par Hardware and Software environment

  - This example runs on APM32F103 MINI Devices.
