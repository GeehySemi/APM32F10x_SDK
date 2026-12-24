/*!
 * @file        readme.txt
 *
 * @brief       This file is routine instruction
 *
 * @version     V1.0.4
 *
 * @date        2022-12-01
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


&par Example Description

This example erases one sector of W25Q64, programs 16 bytes, then reads them
back.

&par Hardware Description

    - QSPI IO0/IO1/IO2: PB13/PB14/PB15
    - QSPI IO3/CLK:    PD8/PD10
    - QSPI CS:         PD12, GPIO, idle high
    - USART1:          115200 8N1, TX only
    - LED2:            PE6, active low

&par Directory contents

  - QSPI/QSPI_ReadWrite/src/apm32f10x_it.c     Interrupt handlers
  - QSPI/QSPI_ReadWrite/src/main.c             Main program

&par IDE environment

  - MDK-ARM V5.36
  - EWARM V8.50.5.26295

&par Hardware and Software environment

  - This example runs on APM32F103 MINI Devices.
