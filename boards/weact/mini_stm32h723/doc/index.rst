.. zephyr:board:: mini_stm32h723

Overview
********

The MiniSTM32H723 Core board is a compact development board equipped with
an STM32H723VGT6 microcontroller. It features a variety of peripherals,
including a user LED and button, a display, camera connector, microSD card
slot, and external SPI and Octo-SPI NOR flash memory.

Key Features

- STM32H723VGT6 microcontroller in LQFP100 package
- ARM 32-bit Cortex-M7 CPU with FPU, up to 550 MHz
- 1 MB internal Flash, 564 KB RAM (320 KB AXI SRAM in Zephyr ``sram0``)
- 2x 22-pin GPIO headers
- USB Type-C connector (USB Full Speed device)
- 1 user LED, user, boot, and reset push-buttons
- 32.768 kHz LSE and 25 MHz HSE crystal oscillators
- External NOR Flash memories: 64-Mbit SPI and 64-Mbit Octo-SPI
- 0.96" ST7735 TFT-LCD 160 x 80 pixels
- Camera (8-bit DCMI) connector
- microSD card slot
- SWD header for external debugger

More information about the board can be found on the `MiniSTM32H723 website`_.

Hardware
********

The MiniSTM32H723 Core board provides the following hardware components:

- STM32H723VGT6 in LQFP100 package
- ARM 32-bit Cortex-M7 CPU with FPU
- 550 MHz max CPU frequency
- VDD from 3.3 V to 5.5 V
- 1 MB Flash
- 564 KB RAM
- 25 MHz High-speed external crystal (HSE)
- 32.768 kHz Low-speed external crystal (LSE)
- 0.96" ST7735 TFT-LCD 160 x 80 pixels (SPI)
- 2x 64-Mbit NOR Flash (SPI1 and OCTOSPI1)
- microSD card slot (SDMMC1)
- Camera (8-bit DCMI) connector with I2C1 control
- USB Type-C connector (USB OTG High-Speed in Full-Speed mode)
- ADC3 input on PC2_C (ADC3_INP0)
- True Random Number Generator (RNG), IWDG, backup SRAM, RTC

More information about STM32H723 can be found here:

- `STM32H723VG on www.st.com`_
- `STM32H723/733/725/735 and STM32H730 reference manual`_
- `STM32H723VG datasheet`_

Supported Features
==================

.. zephyr:board-supported-hw::

Pin Mapping
===========

MiniSTM32H723 Core board has 5 GPIO controllers. These controllers are responsible for pin muxing,
input/output, pull-up, etc.

For more details please refer to `MiniSTM32H723 website`_.

Default Zephyr Peripheral Mapping:
----------------------------------

The MiniSTM32H723 Core board is configured as follows

- USER_LED : PE3
- USER_PB : PC13
- USART1 TX/RX : PA9/PA10
- SPI1 SCK/MISO/MOSI/NSS : PB3/PB4/PD7/PD6 (NOR Flash memory)
- SPI4 SCK/MOSI/NSS : PE12/PE14/PE11 (LCD)
- LCD DC/BACKLIGHT : PE13/PE10
- OCTOSPI1 CLK/NCS/IO0/IO1/IO2/IO3 : PB2/PB6/PD11/PD12/PE2/PD13 (NOR Flash memory)
- SDMMC1 CLK/CMD/CD/D0/D1/D2/D3 : PC12/PD2/PD4/PC8/PC9/PC10/PC11 (microSD card)
- USB DM/DP : PA11/PA12 (USB CDC ACM)
- DCMI HSYNC/PIXCLK/VSYNC : PA4/PA6/PB7
- DCMI D0-D7 : PC6/PC7/PE0/PE1/PE4/PD3/PE5/PE6
- I2C1 SCL/SDA : PB8/PB9 (camera control)
- ADC3_INP0 : PC2_C

System Clock
============

The STM32H723VG System Clock can be driven by an internal or external oscillator,
as well as by the main PLL clock. By default, the System clock is driven
by the PLL clock at 550 MHz. PLL clock is fed by a 25 MHz high speed external clock.
AHB clock is 275 MHz and APB clocks are 137.5 MHz.

Serial Port
===========

The Zephyr console output is assigned to the USB CDC ACM virtual serial port.
Virtual COM port interface. Default communication settings are 115200 8N1.

An auxiliary USART1 port is also enabled on PA9 (TX) and PA10 (RX) at 115200 8N1.

Programming and Debugging
*************************

.. zephyr:board-supported-runners::

The MiniSTM32H723 Core board facilitates firmware flashing via the USB DFU
bootloader. This method simplifies the process of updating images, although
it doesn't provide debugging capabilities. However, the board provides header
pins for the Serial Wire Debug (SWD) interface, which can be used to connect
an external debugger, such as ST-Link.

Flashing
========

To activate the bootloader, follow these steps:

1. Press and hold the BOOT0 key.
2. While still holding the BOOT0 key, press and release the RESET key.
3. Wait for 0.5 seconds, then release the BOOT0 key.

Upon successful execution of these steps, the device will transition into
bootloader mode and present itself as a USB DFU Mode device. You can program
the device using the west tool or the STM32CubeProgrammer.

Flashing an application to MiniSTM32H723
----------------------------------------

Here is an example for the :zephyr:code-sample:`hello_world` application.

First, put the board in bootloader mode as described above. Then build and flash
the application in the usual way. Just add ``CONFIG_BOOT_DELAY=5000`` to the
configuration, so that USB CDC ACM is initialized before any text is printed,
as below:

.. zephyr-app-commands::
   :zephyr-app: samples/hello_world
   :board: mini_stm32h723
   :goals: build flash
   :gen-args: -DCONFIG_BOOT_DELAY=5000

Run a serial host program to connect with your board:

.. code-block:: console

   $ minicom -D <tty_device> -b 115200

Then, press the RESET button, you should see the following message after few seconds:

.. code-block:: console

   Hello World! mini_stm32h723

Replace :code:`<tty_device>` with the port where the board
can be found. For example, under Linux, :code:`/dev/ttyACM0`.

Debugging
---------

The board can be debugged over SWD using an external debugger connected to the
SWD header.

Testing the LEDs in the MiniSTM32H723
*************************************

There is a sample that allows to test that LED on the board are working
properly with Zephyr:

.. zephyr-app-commands::
   :zephyr-app: samples/basic/blinky
   :board: mini_stm32h723
   :goals: build flash
   :gen-args: -DCONFIG_BOOT_DELAY=5000

You can build and flash the examples to make sure Zephyr is running correctly on
your board. The LED definitions can be found in
:zephyr_file:`boards/weact/mini_stm32h723/mini_stm32h723.dts`.

Testing shell over USB in the MiniSTM32H723
*******************************************

There is a sample that allows to test shell interface over USB CDC ACM interface
with Zephyr:

.. zephyr-app-commands::
   :zephyr-app: samples/subsys/shell/shell_module
   :board: mini_stm32h723
   :goals: build flash
   :gen-args: -DCONFIG_BOOT_DELAY=5000

.. _MiniSTM32H723 website:
   https://github.com/WeActStudio/WeActStudio.MiniSTM32H723

.. _STM32H723VG on www.st.com:
   https://www.st.com/en/microcontrollers-microprocessors/stm32h723vg.html

.. _STM32H723/733/725/735 and STM32H730 reference manual:
   https://www.st.com/resource/en/reference_manual/dm00603761-stm32h723733-stm32h725735-and-stm32h730-value-line-advanced-armbased-32bit-mcus-stmicroelectronics.pdf

.. _STM32H723VG datasheet:
   https://www.st.com/resource/en/datasheet/stm32h723vg.pdf
