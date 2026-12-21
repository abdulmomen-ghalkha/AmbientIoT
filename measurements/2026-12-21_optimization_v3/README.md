# Optimization step 3a: pins to analog before STOP2 (21 Dec 2026)

Guide section XII.3 (floating pins), on top of steps 1 and 2. Before each STOP2, USART1, USART2, I2C1 and the ADC are de-initialised and every Port A and Port B pin is set to analog; after waking, the `MX_*_Init` functions restore them. Exception: PA9 (USART1 TX → XIAO RX) is held high, the UART idle level, so the XIAO's input does not float. Branch `optimization/3-gpio-leakage`.

The other half of XII.3, desoldering the SHT31 breakout LED, was **not done** (team decision); its current is to be measured separately and stated in the report.

## Report figures

| Figure | What it shows |
|---|---|
| [fig1_step3a_90s_overview.png](figures/fig1_step3a_90s_overview.png) | Whole 90 s run (30 ms averages): 6.42 mA asleep, three ~1.02 s awake windows at 9.80 mA, 30.0 s apart |
| [fig2_step3a_one_cycle.png](figures/fig2_step3a_one_cycle.png) | One cycle (15.95–17.56 s): the dense spike train appears only while the STM32 is awake |
| [fig3_step3a_vs_previous.png](figures/fig3_step3a_vs_previous.png) | Average current: 9.91 → 9.42 → 9.00 → 6.53 mA |
| [ppk2-app_10s_window_sleep_80-90s.png](ppk2-app_10s_window_sleep_80-90s.png) | PPK2 app, 10 s window in STOP2, 6.41 mA |
| [ppk2-app_1s_window_sleep_89s.png](ppk2-app_1s_window_sleep_89s.png) | PPK2 app, 1 s window in STOP2, 6.42 mA: only the BLE events every 30 ms remain |

No nRF Connect screenshot was taken for this run; data arrived every 30 s (checked on USB before the run).

## Conditions

| Item | Setting |
|---|---|
| Firmware | `AmbientIoT_STM32` on `optimization/3-gpio-leakage`: `Pins_To_Analog()` before and `Pins_Restore()` after STOP2 in `Enter_Stop2()`. XIAO: unoptimized sketch (connected BLE UART). SHT31 LED still fitted |
| Supply | PPK2 source meter, 3.3 V, into the Nucleo 3V3 pin |
| Nucleo | SB14 and SB9 open, USB unplugged |
| BLE connection interval | 30 ms |
| Recording | 90 s, 100 kS/s |

## Results

| | Unoptimized | Step 1 | Step 2 | **Step 3a** |
|---|---|---|---|---|
| Average | 9.91 mA | 9.42 mA | 9.00 mA | **6.53 mA** (two full cycles) |
| Power at 3.3 V | 32.7 mW | 31.1 mW | 29.7 mW | **21.6 mW** |
| Change vs previous | | −5 % | −4.5 % | **−2.47 mA (−27 %)** |
| Change vs unoptimized | | −5 % | −9 % | **−3.38 mA (−34 %)** |

Inside one cycle:

| State | Duration | Step 2 | **Step 3a** |
|---|---|---|---|
| STM32 in STOP2 | ~29 s | 8.98 mA | **6.42 mA** |
| STM32 awake | ~1.02 s | 9.57 mA | 9.80 mA |
| Awake minus asleep | | 0.59 mA | **3.38 mA** |

Wake-ups at 16.246, 46.246 and 76.243 s (30.000 s and 29.997 s apart).

## What the leak is

| Recording | ~4.2 ms spike train | BLE events (0.2 ms pairs every 30 ms) |
|---|---|---|
| Steps 0–2, all the time | present | present |
| Step 3a, STM32 awake | present | present |
| Step 3a, STM32 asleep with pins analog | **gone** | present |

The spike train follows the STM32 pin configuration, not the radio. It switches on within milliseconds of each wake-up, which a BLE link cannot do. The leak costs about **2.8 mA**, the difference between the awake-minus-asleep values of steps 3a and 2.

Most likely source: the **ST-LINK part of the Nucleo**, which has no supply with SB14 open but is still wired to STM32 pins: PA2/PA15 (USART2, virtual COM port) and PA13/PA14 (SWD). A pin driven high feeds the unpowered ST-LINK through its input protection, and the partly powered ST-LINK draws current in periodic bursts. Not yet confirmed which pin; a test build that sets only PA2, or only PA13/PA14, to analog would tell. The course code review had already listed "USART2 not de-initialised before sleep" as an issue.

**Correction to steps 1 and 2:** the ~4.2 ms spike train was first read as a 4.2 ms BLE connection interval. The BLE interval was 30 ms in all runs, so all steps compare directly.

## Interpretation

- **Setting the pins to analog is the largest saving so far (−27 %)**, much larger than the guide's "hundreds of microamps" for floating inputs, because on this board one or more pins were driving the unpowered ST-LINK.
- **The awake window now costs 3.38 mA for ~1 s every 30 s (~0.11 mA average)**, because the leak returns while the pins are configured. De-initialising USART2 for the whole cycle (it is only used for debug `printf`, which goes nowhere) would remove that too.
- **The remaining 6.42 mA floor** is mainly the XIAO keeping the BLE connection, plus the SHT31 LED and the board. Steps 4 and 5 address the XIAO.

## Files

| File | Content |
|---|---|
| `step3a_pins-analog_90s.ppk2` | PPK2 recording, 90 s, 100 kS/s |
| `figures/` | Report figures 1–3 |
| `ppk2-app_*.png` | PPK2 app screenshots |
