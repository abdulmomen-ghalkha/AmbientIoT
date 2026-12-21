# Optimization step 2: STOP2 + RTC wake-up (21 Dec 2026)

Guide section XII.2, on top of step 1. The 29 s `HAL_Delay` is replaced by **STOP2**; the RTC wake-up timer (LSE 32.768 kHz, 1 Hz, counter 29) wakes the STM32 every **30 s**. Branch `optimization/2-stop2`.

## Report figures

| Figure | What it shows |
|---|---|
| [fig1_step2_90s_overview.png](figures/fig1_step2_90s_overview.png) | Whole 90 s run (42 ms averages): three ~1.0 s awake windows exactly 30.0 s apart, STOP2 in between |
| [fig2_step2_one_cycle.png](figures/fig2_step2_one_cycle.png) | One cycle (25.3–26.9 s): RTC wake-up, ~1.0 s awake at 9.57 mA, send, back to STOP2 at 8.98 mA |
| [fig3_step2_vs_previous.png](figures/fig3_step2_vs_previous.png) | Average current: 9.91 → 9.42 → 9.00 mA |
| [ppk2-app_10s_window_25-35s.png](ppk2-app_10s_window_25-35s.png) | PPK2 app, 10 s window including the first awake window, 9.05 mA |
| [ppk2-app_1s_window_sleep_30s.png](ppk2-app_1s_window_sleep_30s.png) | PPK2 app, 1 s window with the STM32 in STOP2, 8.99 mA |
| [2026-12-21_nrf-connect_ppk2-power_step2.jpeg](2026-12-21_nrf-connect_ppk2-power_step2.jpeg) | nRF Connect on PPK2 power: `Moist=0.00 Temp=22.74 C Hum=26 %` |

Figures 1–3 are generated from `step2_stop2_90s.ppk2` (100 kS/s).

## Conditions

| Item | Setting |
|---|---|
| Firmware | `AmbientIoT_STM32` on `optimization/2-stop2`: `Enter_Stop2()` after `Transmit_Data()`, RTC wake-up counter 29 (`MEASUREMENT_PERIOD_S 30`), "debug in STOP" disabled. Still unchanged: the two 500 ms `HAL_Delay` in the active window, GPIO not set to analog (step 3). XIAO: unoptimized sketch (connected BLE UART) |
| Supply | PPK2 source meter, 3.3 V, into the Nucleo 3V3 pin |
| Nucleo | SB14 and SB9 open, USB unplugged |
| Phone | Connected in nRF Connect, notifications on, data every 30 s |
| BLE connection interval | 30 ms (0.2 ms spike pairs). The ~4.2 ms spike train is a pin leak, see step 3a |
| Recording | 90 s, 100 kS/s |

## Results

| | Unoptimized (8 Dec) | Step 1 | **Step 2** |
|---|---|---|---|
| Average | 9.91 mA | 9.42 mA | **9.00 mA** (two full cycles, 25.56–85.56 s) |
| Power at 3.3 V | 32.7 mW | 31.1 mW | **29.7 mW** |
| Change vs previous step | | −0.49 mA (−5 %) | **−0.42 mA (−4.5 %)** |
| Change vs unoptimized | | −5 % | **−0.91 mA (−9.2 %)** |
| BLE interval | 30 ms | 30 ms | 30 ms |

Inside one step 2 cycle:

| State | Duration | Current |
|---|---|---|
| STM32 in STOP2 | ~29.0 s | **8.98 mA** |
| STM32 awake (read, 2 × 500 ms wait, send) | ~1.015 s | 9.57 mA (+0.59 mA) |

Cycles found in the data:

| Cycle | RTC wake-up | Back in STOP2 | BLE notification |
|---|---|---|---|
| 1 | 25.558 s | ~26.57 s | 26.611 s (5.9 µC, peak 29.8 mA; other events ~3.2 µC) |
| 2 | 55.557 s | ~56.57 s | 56.611 s (9.4 µC, peak 30.1 mA) |
| 3 | 85.558 s | ~86.57 s | 86.612 s (5.3 µC, peak 28.8 mA) |

The wake-ups are 30.000 s apart. The notification appears ~40 ms after the STM32 has gone back to sleep, at the same offset (wake + 1.053 s) in all three cycles: the XIAO receives the frame and sends it at a later connection event.

## Interpretation

- **STOP2 works and removes almost all of the STM32's own consumption.** Awake, the STM32 and sensors add ~0.59 mA; averaged over 30 s that is ~0.02 mA. In step 1 the STM32 drew ~0.4–0.5 mA all the time (running at 4 MHz inside `HAL_Delay`), which is the 0.42 mA saved here.
- **The node still draws ~9 mA while the STM32 sleeps.** About 2.8 mA of it is a leak through STM32 pins that keep their configuration in STOP2, seen as a spike train every ~4.2 ms; step 3a removes it by setting the pins to analog. The rest is the XIAO keeping the BLE connection (events every 30 ms), the SHT31 breakout's LED and the board. (First read as a 4.2 ms BLE interval; corrected after step 3a.)
- **What comes next:** step 3a (pins to analog) removes the pin leak; steps 4 and 5 attack the XIAO's connection, where most of the remaining energy goes.
- The 500 ms waits in the active window are still `HAL_Delay` (active). They cost ~0.59 mA × 1 s every 30 s ≈ 0.02 mA on average, so they are not worth optimizing before the BLE side.

## Flashing note

After this step the STM32 sleeps ~97 % of the time with debug disabled in STOP, so a normal SWD connect fails ("No STM32 target found"). Flash with **connect under reset** (CubeIDE: Debug Configurations → Debugger → Reset behaviour → Connect under reset; CLI: `mode=UR`), with SB14 and SB9 closed and USB connected.

## Files

| File | Content |
|---|---|
| `step2_stop2_90s.ppk2` | PPK2 recording, 90 s, 100 kS/s |
| `figures/` | Report figures 1–3 |
| `ppk2-app_*.png` | PPK2 app screenshots |
| `2026-12-21_nrf-connect_ppk2-power_step2.jpeg` | nRF Connect screenshot |
