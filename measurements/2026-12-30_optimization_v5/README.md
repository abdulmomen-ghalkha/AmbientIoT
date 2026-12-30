# Optimization step 5: BLE hardware optimizations (30 Dec 2026)

Guide section XII.5, on top of steps 1–4. Branch `optimization/5-ble-hardware`.

- **Wake-up interrupt.** The XIAO no longer polls its UART. Between messages it suspends its loop with an interrupt armed on its RX pin. The STM32 sends a single 0xFF byte, whose falling edge wakes the XIAO; 10 ms later the STM32 sends the data. The XIAO starts its UART only to read the message and stops it again afterwards.
- **TX power** +4 dBm → −4 dBm.
- **DC-DC converter** of the nRF52840 enabled.
- **All LEDs off** (red, green, blue and the library's connection LED).

## Report figures

| Figure | What it shows |
|---|---|
| [fig1_step5_90s_overview.png](figures/fig1_step5_90s_overview.png) | Whole 90 s run (30 ms averages, log scale): 0.130 mA idle, three 1.04 s STM32 awake windows at 3.93 mA, each followed by a ~2 s burst, 30.0 s apart |
| [fig2_step5_one_cycle.png](figures/fig2_step5_one_cycle.png) | One cycle (13.3–16.9 s, log scale): STM32 awake window with the pin-leak spikes, then ~20 advertising events |
| [fig3_step5_vs_previous.png](figures/fig3_step5_vs_previous.png) | Average current: 9.91 → 9.42 → 9.00 → 6.53 → 6.36 → 0.266 mA |
| [fig4_step5_charge_per_cycle.png](figures/fig4_step5_charge_per_cycle.png) | Charge per 30 s cycle: the STM32 awake window is now the largest part |
| [ppk2-app_10s_window_wakeup.png](ppk2-app_10s_window_wakeup.png) | PPK2 app, 10 s window with one wake-up and burst, 537 µA |
| [ppk2-app_10s_window_idle.png](ppk2-app_10s_window_idle.png) | PPK2 app, 10 s idle window between wake-ups, 129.82 µA: base ~115 µA with the small spike train up to ~200 µA |
| [ppk2-app_1s_window_wakeup.png](ppk2-app_1s_window_wakeup.png) | PPK2 app, 1 s window across the start of a wake-up, 2.59 mA |
| [ppk2-app_1s_window_stm32-awake.png](ppk2-app_1s_window_stm32-awake.png) | PPK2 app, 1 s window inside the STM32 awake window, 3.87 mA: the pin-leak spikes to ~24 mA every 4.25 ms |
| [ppk2-app_1s_window_burst.png](ppk2-app_1s_window_burst.png) | PPK2 app, 1 s window inside the burst, 198 µA: advertising events of ~10 mA every ~104 ms |
| [nrf_Connect_EcoNode.jpeg](nrf_Connect_EcoNode.jpeg) | nRF Connect Scanner during this run: EcoNode, not connectable, packets in groups ~30 s apart, manufacturer data `FFFF 5008 8C0A 0000` = 21.28 °C, 27.00 %RH, ADC 0. RSSI −76 dBm (step 4: −65 dBm at +4 dBm) |

No 1 s idle screenshot was taken for this run; the 10 s idle window above shows the same floor, and the merged step 4+5 run of 28 Dec (same firmware, not committed) showed 132 µA in a 1 s idle window.

## Conditions

| Item | Setting |
|---|---|
| Firmware | STM32: `optimization/5-ble-hardware` (`52c8831`), flashed 30 Dec. XIAO: `AmbientIoT_BLE.ino` from the same branch, built for `Seeeduino:nrf52:xiaonRF52840`, flashed 30 Dec |
| BLE | Non-connectable advertising, name "EcoNode", manufacturer data as in step 4, interval 100 ms, 2 s per burst, −4 dBm, DC-DC on |
| Supply | PPK2 source meter, 3.3 V, into the Nucleo 3V3 pin |
| Nucleo | SB14 and SB9 open, USB unplugged |
| Recording | 90 s, 100 kS/s |

## Results

| | Unoptimized | Step 1 | Step 2 | Step 3a | Step 4 | **Step 5** |
|---|---|---|---|---|---|---|
| Average | 9.91 mA | 9.42 mA | 9.00 mA | 6.53 mA | 6.36 mA | **0.266 mA** (two full cycles) |
| Power at 3.3 V | 32.7 mW | 31.1 mW | 29.7 mW | 21.6 mW | 21.0 mW | **0.88 mW** |
| Change vs previous | | −5 % | −4.5 % | −27 % | −2.6 % | **−6.09 mA (−96 %)** |
| Change vs unoptimized | | −5 % | −9 % | −34 % | −36 % | **−9.64 mA (−97.3 %)** |

Inside one cycle (mean of the three cycles):

| Phase | Duration | Average | Charge per cycle |
|---|---|---|---|
| Idle: STM32 in STOP2, XIAO suspended | ~27.1 s | 0.130 mA | 3.52 mC (44 %) |
| STM32 awake (XIAO wakes at its end) | 1.04 s | 3.93 mA | 4.09 mC (51 %) |
| BLE burst | ~2 s | 0.20 mA | 0.36 mC (5 %) |
| **Whole cycle** | **30.00 s** | **0.266 mA** | **7.97 mC** |

- Wake-ups at 13.550, 43.549 and 73.548 s (29.999 s apart).
- Advertising: ~20 events per burst, one every ~104 ms. Each event peaks at **~10 mA** (step 4: 22.5 mA), is 1.4 ms wide and costs **~7 µC** above the base (step 4: 23 µC, −70 %). Between events the board draws 115 µA.
- Idle floor: 120 µA base plus a train of small spikes every 4.37 ms (step to ~190 µA, decaying over ~1 ms), together 130 µA. The spike train is absent during the burst, when the XIAO's wake-up interrupt is detached; its source is not identified. It costs ~10 µA.
- A spike of ~50 mA for ~40 µs occurs at the start of each wake-up, as in step 4; its charge is negligible.

## Comparison with the guide

The guide's optimized profile (section XII, summary) shows a static floor of **~0.6 mA** and active peaks of **~12 mA** every 30 s. This run has a floor of **0.130 mA** and radio peaks of **~10 mA**: the floor is about 4.5× lower than the guide's reference, without desoldering the SHT31 LED.

## Interpretation

- **Removing the XIAO's busy polling is the largest single saving of the project.** The idle current falls from 6.60 to 0.130 mA, confirming the step 4 finding that polling cost ~5.5 mA and the always-on UART ~1 mA.
- **−4 dBm and the DC-DC converter cut each advertising event by ~70 %** (23 → 7 µC). The whole burst now costs only 0.36 mC per cycle, 5 % of the budget.
- **The STM32 awake window is now the largest part (51 %).** It lasts 1.04 s because of two `HAL_Delay(500)` calls (moisture settling, and the wait before sending), and it carries the pin leak into the unpowered ST-LINK: spikes to ~24 mA every 4.25 ms, as in steps 3a and 4. Step 6 shortens the window to ~40 ms and keeps USART2 off, which should bring the average to about **0.14 mA**.
- **The remaining idle floor of 0.13 mA** is far above the two chips' own sleep currents (a few µA each). Likely contributors are the SHT31 breakout's LED and regulator, the XIAO's QSPI flash and regulator, and the Nucleo board. Finding them is optional work beyond the guide.

## Files

| File | Content |
|---|---|
| `step5_ble-hardware_90s.ppk2` | PPK2 recording, 90 s, 100 kS/s |
| `figures/` | Report figures 1–4 |
| `ppk2-app_*.png` | PPK2 app screenshots |
| `nrf_Connect_EcoNode.jpeg` | nRF Connect Scanner screenshot |
