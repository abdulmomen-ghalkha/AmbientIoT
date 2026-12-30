# Optimization step 6: short STM32 active window, USART2 off (30 Dec 2026)

Not part of the guide; added after step 5 showed that the STM32 awake window had become the largest cost (51 % of the charge per cycle). On top of steps 1–5. Branch `optimization/6-active-window`; only the STM32 firmware changes, the XIAO keeps the step 5 sketch.

- **Moisture settling** `HAL_Delay(500)` → `HAL_Delay(10)`, the value used in the course code.
- **The 500 ms wait between reading the sensors and sending is removed.** It came from a teammate commit (`c9dbc3c`) and had no function.
- **USART2 stays off.** It is still initialised once at boot (CubeMX code unchanged), de-initialised before the first STOP2 and no longer re-initialised after waking. USART2 only carried debug `printf` to the unpowered ST-LINK, and its TX pin PA2 is the most likely path of the leak found in step 3a.

## Report figures

| Figure | What it shows |
|---|---|
| [fig1_step6_90s_overview.png](figures/fig1_step6_90s_overview.png) | Whole 90 s run (30 ms averages, log scale): 0.130 mA idle, three 45 ms wake-ups each followed by a ~2 s burst, 30.0 s apart |
| [fig2_step6_wakeup_zoom.png](figures/fig2_step6_wakeup_zoom.png) | The whole 45 ms active window at 0.1 ms resolution: SHT31 measurement, moisture settle and ADC, XIAO wake-up and data transfer, first advertisement |
| [fig3_step6_vs_previous.png](figures/fig3_step6_vs_previous.png) | Average current of all steps (log scale): 9.91 → … → 0.266 → 0.137 mA |
| [fig4_step6_charge_per_cycle.png](figures/fig4_step6_charge_per_cycle.png) | Charge per 30 s cycle, step 5 vs step 6 |
| [ppk2-app_10s_window_wakeup.png](ppk2-app_10s_window_wakeup.png) | PPK2 app, 10 s window with one wake-up and burst, 153 µA |
| [ppk2-app_1s_window_wakeup.png](ppk2-app_1s_window_wakeup.png) | PPK2 app, 1 s window with the wake-up and the start of the burst, 289 µA |
| [ppk2-app_1s_window_burst.png](ppk2-app_1s_window_burst.png) | PPK2 app, 1 s window inside the burst, 198 µA: advertising events of ~10 mA every ~105 ms |
| [ppk2-app_1s_window_idle.png](ppk2-app_1s_window_idle.png) | PPK2 app, 1 s idle window, 130 µA: base ~120 µA with the small spike train every ~4.4 ms |
| [nrf_Connect_EcoNode.jpeg](nrf_Connect_EcoNode.jpeg) | nRF Connect Scanner during this run: EcoNode, not connectable, packets in groups ~30 s apart, manufacturer data `FFFF 5C08 8C0A 0000` = 21.40 °C, 27.00 %RH, ADC 0 |
| [2026-12-30_ppk2-profiling-setup_optimized.jpeg](2026-12-30_ppk2-profiling-setup_optimized.jpeg) | Photo of the optimized setup during this run: breadboard with Nucleo L412KB, SHT31, XIAO and soil sensor, powered through the PPK2 (source meter, 3.3 V), USB unplugged |

## Conditions

| Item | Setting |
|---|---|
| Firmware | STM32: `optimization/6-active-window` (`81735da`), flashed 30 Dec. XIAO: step 5 sketch, unchanged |
| BLE | As in step 5: non-connectable, "EcoNode", 100 ms interval, 2 s per burst, −4 dBm, DC-DC on |
| Supply | PPK2 source meter, 3.3 V, into the Nucleo 3V3 pin |
| Nucleo | SB14 and SB9 open, USB unplugged |
| Recording | 90 s, 100 kS/s |

## Results

| | Unoptimized | Step 1 | Step 2 | Step 3a | Step 4 | Step 5 | **Step 6** |
|---|---|---|---|---|---|---|---|
| Average | 9.91 mA | 9.42 mA | 9.00 mA | 6.53 mA | 6.36 mA | 0.266 mA | **0.137 mA** (two full cycles) |
| Power at 3.3 V | 32.7 mW | 31.1 mW | 29.7 mW | 21.6 mW | 21.0 mW | 0.88 mW | **0.45 mW** |
| Change vs previous | | −5 % | −4.5 % | −27 % | −2.6 % | −96 % | **−0.129 mA (−48 %)** |
| Change vs unoptimized | | −5 % | −9 % | −34 % | −36 % | −97.3 % | **−9.77 mA (−98.6 %, 72× lower)** |

Inside one cycle (mean of the three cycles):

| Phase | Duration | Average | Charge per cycle | Step 5 |
|---|---|---|---|---|
| Idle: STM32 in STOP2, XIAO suspended | ~27.9 s | 0.130 mA | 3.62 mC (88 %) | 3.52 mC |
| STM32 active window | **45 ms** | ~2.4 mA | **0.10 mC (2.5 %)** | 4.09 mC (1.04 s) |
| BLE burst | ~2.04 s | 0.19 mA | 0.39 mC (9.5 %) | 0.36 mC |
| **Whole cycle** | **30.00 s** | **0.137 mA** | **4.11 mC** | 7.97 mC |

The 45 ms active window (figure 2):

| Part | Duration | Current | Charge |
|---|---|---|---|
| SHT31 measurement (high repeatability, clock stretching) | 15.0 ms | 1.72 mA | 26 µC |
| Moisture sensor on, 10 ms settle, ADC conversion | 11.7 ms | 0.98 mA | 12 µC |
| 0xFF wake byte, XIAO awake with UART on, 10 ms wait, data sent; STM32 then enters STOP2 | 14.2 ms | 4.53 mA | 64 µC |
| First advertising event | ~4 ms | | ~9 µC |

- Wake-ups at 13.164, 43.164 and 73.163 s (30.000 s and 29.999 s apart).
- **The pin-leak spikes are gone.** The highest sample of the whole run is 11.2 mA (an advertising event); steps 3a–5 had spikes to ~24 mA every 4.25 ms while the STM32 was awake. The ~50 mA spike at each wake-up in steps 4 and 5 is also gone.
- Advertising: 20–21 events per burst, one every ~105 ms, peaks ~10 mA, ~8 µC each.
- Idle floor unchanged from step 5: 120 µA base plus the small spike train every ~4.4 ms, 130 µA in total.

## Interpretation

- **Shortening the active window halves the average again (−48 %).** The window costs 0.10 mC instead of 4.09 mC (−97.5 %), from two effects: it is 23× shorter, and without USART2 there is no current into the unpowered ST-LINK. This confirms USART2 (PA2 TX, PA15 RX, wired to the ST-LINK's virtual COM port) as the leak path suspected in step 3a: the SWD pins PA13/PA14 were analog during the awake window in both step 5 and step 6, so they cannot explain the difference.
- **The XIAO's wake-up is now the largest part of the active window (64 %).** It is awake for 14 ms at ~3.5 mA above the STM32: the 10 ms the STM32 waits after the wake byte plus the transfer. A shorter wait (1–2 ms, if the XIAO wakes reliably) would save ~40 µC per cycle, about 1 % of the total.
- **The idle floor is now 88 % of the budget.** Every further gain has to come from the 130 µA: the SHT31 breakout's LED and regulator (LED not desoldered, team decision), the XIAO's QSPI flash and regulator, the Nucleo board, and the small spike train of ~10 µA. A longer measurement period (guide XII.1) no longer helps much: at 60 s instead of 30 s the average would fall only from 0.137 to ~0.134 mA.
- **Compared with the guide's optimized profile** (floor ~0.6 mA, peaks ~12 mA), the floor here is 4.6× lower and the peaks ~10 mA.

## Files

| File | Content |
|---|---|
| `step6_active-window_90s.ppk2` | PPK2 recording, 90 s, 100 kS/s |
| `figures/` | Report figures 1–4 |
| `ppk2-app_*.png` | PPK2 app screenshots |
| `nrf_Connect_EcoNode.jpeg` | nRF Connect Scanner screenshot |
| `2026-12-30_ppk2-profiling-setup_optimized.jpeg` | Setup photo |
