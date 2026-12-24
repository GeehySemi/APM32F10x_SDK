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

Standard SPI read and write of a W25Q64JV through QSPI, with the byte
transfer done in QSPI_IRQHandler. The same flow as QSPI_ReadWrite:
erase sector 0, program 16 bytes 00-0F, read them back, print the data,
and turn LED2 on when they match.

  - USART1: 115200, 8 data bits, 1 stop bit, no parity
  - QSPI SCK is HCLK/8. QSPI_INT_TFE moves the bytes.
  - If status-register block protection is set, it is cleared before the erase.

&par Directory contents

  - QSPI/QSPI_ReadWriteInterrupt/Source/apm32f10x_int.c    Interrupt handlers
  - QSPI/QSPI_ReadWriteInterrupt/Source/main.c             Main program

&par IDE environment

  - MDK-ARM V5.36
  - EWARM V8.50.5.26295

&par Hardware and Software environment

  - This example runs on APM32F103 MINI Devices.
