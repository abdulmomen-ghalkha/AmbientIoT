# Optimization step 1: duty cycle extension (21 Dec 2026)

Guide section XII.1. One measurement every **30 s** instead of every ~1.5 s. The wait is still `HAL_Delay` (active wait); STOP2 is step 2. Branch `optimization/1-duty-cycle`, built on tag `v1-unoptimized`.

## Report figures

| Figure | What it shows |
|---|---|
| [fig1_step1_90s_overview.png](figures/fig1_step1_90s_overview.png) | Whole 90 s run, three measurement cycles marked (sensor read and send) |
| [fig2_step1_one_cycle.png](figures/fig2_step1_one_cycle.png) | One cycle (23.6–25.2 s): SHT31 read, 500 ms moisture wait, 500 ms wait, send. The current does not change, because the CPU never sleeps |
| [fig3_step1_transmission_zoom.png](figures/fig3_step1_transmission_zoom.png) | Raw samples around the send at 24.855 s: one connection event slightly larger than the others |
| [fig4_step1_vs_baseline.png](figures/fig4_step1_vs_baseline.png) | Average current: 9.91 mA unoptimized vs 9.42 mA step 1 |
| [ppk2-app_10s_window_20-30s.png](ppk2-app_10s_window_20-30s.png) | PPK2 app, 10 s window, 9.41 mA |
| [ppk2-app_1s_transmission_24.85s.png](ppk2-app_1s_transmission_24.85s.png) | PPK2 app, 1 s window, cursor on the send at 24.852 s |
| [ppk2-app_1s_window_25s.png](ppk2-app_1s_window_25s.png) | PPK2 app, 1 s window just after the first send |
| [2026-12-21_nrf-connect_ppk2-power.jpeg](2026-12-21_nrf-connect_ppk2-power.jpeg) | nRF Connect on PPK2 power: `Moist=0.00 Temp=22.50 C Hum=26 %` |

Figures 1–4 are generated from `step1_duty-cycle_90s.ppk2` (100 kS/s) with a Python script; the PPK2 app screenshots are from the same recording.

## Conditions

| Item | Setting |
|---|---|
| Firmware | `AmbientIoT_STM32/Core/Src/main.c` on `optimization/1-duty-cycle`: `MEASUREMENT_PERIOD_MS 30000`, idle wait `HAL_Delay(29000)` after the send. XIAO: unchanged unoptimized sketch (connected BLE UART) |
| Supply | PPK2 source meter, 3.3 V, into the Nucleo 3V3 pin |
| Nucleo | SB14 and SB9 open, USB unplugged |
| Phone | Connected in nRF Connect, notifications on UART TX enabled |
| Recording | 90 s, 100 kS/s |

## Results

| | Step 1 | Unoptimized (8 Dec) |
|---|---|---|
| **Average, steady part** | **9.42 mA** (7–66 s) | 9.91 mA |
| Power at 3.3 V | 31.1 mW | 32.7 mW |
| Change | **−0.49 mA (−5 %)** | |
| Floor (1st percentile, 7–66 s) | 7.75 mA | 7.75 mA |
| Median (7–66 s) | 8.76 mA | 8.94 mA |
| BLE connection interval | 30 ms | 30 ms |
| ~4.3 ms spike train (pin leak into the unpowered ST-LINK, found in step 3a) | present | present |
| Average over all 90 s | 9.29 mA | |

Timeline of the recording:

| Time | Average | What happens |
|---|---|---|
| 0–6 s | 10.75 mA | Phone still connecting (service discovery). Highest single sample 166 mA at 3.27 s |
| 7–66 s | 9.42 mA | Steady: BLE events every 30 ms plus the ~4.3 ms leak spike train |
| ~67 s | | 46 mA spike, then the leak spike train changes (~4.3 → ~4.5 ms) |
| 68–84 s | 8.36 mA | ~1 mA lower; cause not identified (see note below) |
| 85–90 s | 9.01 mA | Rises again |

Measurement cycles found in the data (30.0 s apart):

| Cycle | Sensor read starts | Send to phone | Send event |
|---|---|---|---|
| 1 | 23.83 s | 24.855 s | 0.58 ms, 5.1 µC, peak 26.4 mA (normal event: 2.4 µC) |
| 2 | 53.86 s | 54.885 s | 0.86 ms, 8.6 µC, peak 27.2 mA (normal: 2.4 µC) |
| 3 | 83.90 s | 84.945 s | 0.62 ms, 4.5 µC, peak 23.2 mA (normal: 1.1 µC) |

The send follows the read by ~1.03 s: 500 ms moisture settle in `Read_Sensors()` plus the 500 ms `HAL_Delay` before `Transmit_Data()`.

## Interpretation

- **The saving is small (5 %), as the guide predicts.** Measuring 20 times less often removes very little, because the active work was never the main cost. The STM32 runs at full speed inside `HAL_Delay`, so it draws the same current waiting as working.
- **The transmission itself is almost free in this architecture.** With a connected BLE link, the XIAO and phone exchange a connection event every 30 ms (the 0.2 ms spike pairs) whether or not there is data. The send coincides with one of these events and adds a few µC every 30 s. The cost is keeping the connection alive, which is what step 4 (burst beaconing) removes.
- **Correction (found in step 3a):** the dense spikes every ~4.3 ms were first read as BLE connection events. They are not: they vanish when the STM32 pins are set to analog, while the BLE pairs every 30 ms stay. They are most likely the unpowered ST-LINK being fed through STM32 pins (VCP TX PA2, SWD PA13/PA14), ~2.8 mA. The BLE interval was 30 ms in every run, so the steps compare directly.
- **Unexplained ~1 mA drop at 67–84 s.** It comes with a change in the leak spike train, so it is probably the same leak changing state, not the firmware. The report uses the 7–66 s window, which matches the baseline's behaviour.
- The slow ~2 s groups of 25–30 mA spikes in the 10 s screenshot are BLE link activity from the phone side, not the STM32 cycle (that is 30 s).

## Problem found during this step

The first recording (`invalid_sb9-closed_ppk2-20261221T145710.ppk2`, kept locally, not committed) was flat with no notifications on PPK2 power, while the board worked on USB. **SB9 was still closed**: with the ST-LINK unpowered, its reset line holds the STM32 in reset (guide section IX). The XIAO still connected to the phone but never received data. After opening SB9, the node ran normally. **Before every external-power run, check that both SB14 and SB9 are open.**

## For the next steps

Wire the PPK2 logic port so events are visible in the PPK2 app without searching: VCC to Nucleo 3V3, GND to GND, **D0 to PA9** (USART1 TX to the XIAO, marks the send), **D1 to PB1** (moisture sensor power, marks the 500 ms measurement window).

## Files

| File | Content |
|---|---|
| `step1_duty-cycle_90s.ppk2` | PPK2 recording, 90 s, 100 kS/s (open in nRF Connect Power Profiler) |
| `figures/` | Report figures 1–4 |
| `ppk2-app_*.png` | PPK2 app screenshots |
| `2026-12-21_nrf-connect_ppk2-power.jpeg` | nRF Connect screenshot |
