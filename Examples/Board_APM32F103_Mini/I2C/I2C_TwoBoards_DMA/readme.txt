/*!
 * @file        readme.txt
 *
 * @brief       This file is routine instruction
 *
 * @version     V1.0.5
 *
 * @date        2026-11-09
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

This example shows how to transfer an I2C buffer between two boards with DMA.
The payload bytes are moved by DMA. The CPU handles the address, STOP and NACK
phases, because the APM32F103 I2C has one DMA request enable and no automatic end.

Load I2C_TwoBoards_DMA_Slave into the slave board and
I2C_TwoBoards_DMA_Master into the master board. Start the slave first.
Connect PB6, PB7 and GND. PB6 and PB7 need external pull-ups.

 - Slave own address = 0x50 (7-bit), programmed as 0xA0
 - Speed = 100 kHz, standard mode, 7-bit addressing
 - Buffer size = 50. The master sends 0, 1, 2, ... and then reads the buffer back.
 - Slave receive: DMA1 channel 7, I2C1 DATA -> rxBuffer
 - Slave transmit: DMA1 channel 6 echoes rxBuffer
 - Master transmit: DMA1 channel 6
 - Master receive: DMA1 channel 7, with the LAST bit generating NACK on the final byte

Both boards print the result on USART1. The master turns LED2 on when the
received echo matches, and LED3 on when it does not.

&par Hardware Description

   I2C     BOARD1    BOARD2
   SCL      PB6            PB6     (External Pull up resistance)
   SDA      PB7            PB7     (External Pull up resistance)

using USART1 TX (PA9).
  - USART1 configured as follow:
  - BaudRate = 115200
  - Word Length = USART_WordLength_8b
  - Stop Bit = USART_StopBits_1
  - Parity = USART_Parity_No
  - Hardware flow control disabled (RTS and CTS signals)
  - Transmit enabled

&par Directory contents

  - I2C/I2C_TwoBoards_DMA/I2C_TwoBoards_DMA_Master/Source/apm32f10x_int.c     Interrupt handlers
  - I2C/I2C_TwoBoards_DMA/I2C_TwoBoards_DMA_Master/Source/main.c              Main program
  - I2C/I2C_TwoBoards_DMA/I2C_TwoBoards_DMA_Slave/Source/apm32f10x_int.c      Interrupt handlers
  - I2C/I2C_TwoBoards_DMA/I2C_TwoBoards_DMA_Slave/Source/main.c               Main program

&par IDE environment

  - MDK-ARM V5.36
  - EWARM V8.50.5.26295

&par Hardware and Software environment

  - This example runs on APM32F103_MINI Devices.
