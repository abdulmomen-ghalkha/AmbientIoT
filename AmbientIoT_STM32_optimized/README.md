# Optimized STM32 firmware (course reference, unchanged)

This is the course-provided `IoT_test` project from `IoT_test.zip` (course WeTransfer, 11 Sep 2026), copied **without code changes**. It is the starting point for the optimized node; our fixes come in later, separate commits so each change can be measured with the PPK2.

What was left out of the zip: the IAR `EWARM/` folder, the `Debug/` build output, `main_backup.c` (not part of the build), the unused CMSIS parts (DSP, NN, RTOS) and macOS `.DS_Store` files. The STM32CubeIDE launch file was also dropped, because it pointed to a path on the course author's Mac; CubeIDE creates a new one the first time you debug.

## What the code does

| | |
|---|---|
| Board | NUCLEO-L412KB (STM32L412KBU3), same pins as `AmbientIoT_STM32/` |
| Cycle | Wakes from **STOP2** by the RTC wake-up timer (LSE, 1 Hz clock, counter 30, so about every **31 s**) |
| Per wake-up | `HAL_Delay(2000)`, read the SHT31 (I2C1, command 0x2400), power the soil sensor on PB1 for 10 ms and read ADC1_IN9 (PA4), send to the XIAO |
| UART to XIAO | USART1, 115200 baud: wake byte `0xFF`, 10 ms pause, then `STX` + `T,H,ADC` (CSV, e.g. `23.5,45.2,1234`) + `ETX` |
| Before sleep | De-initialises USART1, I2C1 and ADC1, sets **all** GPIOA/GPIOB pins to analog, suspends SysTick, enters STOP2 |
| After wake-up | Restores the clock, re-initialises GPIO, USART1, I2C1 and ADC1 |

## Opening and flashing

1. In STM32CubeIDE: **File → Import → General → Existing Projects into Workspace**, and select the `AmbientIoT_STM32_optimized/STM32CubeIDE` folder. The project is called **IoT_test**.
2. Build, then flash with the ST-LINK as for the unoptimized project.
3. **Reflashing after the first run:** before each sleep the code sets PA13/PA14 (the debug pins) to analog, so the debugger loses the chip. Flash during the 2 s window after power-up or a reset, or use STM32CubeProgrammer with **Mode: Under reset**.

## Known issues (to fix later, one at a time)

1. `HAL_Delay(2000)` runs on **every** wake-up (`main.c`, "ADD THIS"), keeping the MCU awake for 2 s per cycle. Plan: keep it once at boot only (it doubles as the reflash window).
2. No CRC check on the SHT31 data and I2C errors are ignored. Plan: reuse `sht3x.c` from `AmbientIoT_STM32/`.
3. USART2 (ST-LINK virtual COM port) is not de-initialised before sleep, and `__io_putchar` discards all `printf` output.
4. The RTC counter of 30 gives a 31 s period (the wake-up timer counts value + 1).
