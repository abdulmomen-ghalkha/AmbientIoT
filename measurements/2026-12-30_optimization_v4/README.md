# Optimization step 4: BLE burst beacon (30 Dec 2026)

Guide section XII.4, on top of steps 1–3a. The XIAO no longer keeps a BLE UART connection. It waits for the STM32's message on its UART, puts the values into the manufacturer data of a non-connectable advertisement, advertises every 100 ms for 2 s and then stops the radio. The STM32 firmware is the same as step 3a apart from the message format. Branch `optimization/4-ble-beacon`.

What step 4 does **not** change yet (that is step 5, XII.5): the XIAO still polls its UART all the time, transmits at +4 dBm, uses the LDO instead of the DC-DC converter, and only the blue LED is switched off.

## Report figures

| Figure | What it shows |
|---|---|
| [fig1_step4_90s_overview.png](figures/fig1_step4_90s_overview.png) | Whole 90 s run (30 ms averages): 6.60 mA idle, three 1.03 s awake windows at 9.94 mA, each followed by a 2 s burst at 1.31 mA, 30.0 s apart |
| [fig2_step4_one_cycle.png](figures/fig2_step4_one_cycle.png) | One cycle (9.3–13.1 s): STM32 awake, then the 2 s burst with ~20 advertising events |
| [fig3_step4_vs_previous.png](figures/fig3_step4_vs_previous.png) | Average current: 9.91 → 9.42 → 9.00 → 6.53 → 6.36 mA |
| [fig4_step4_charge_per_cycle.png](figures/fig4_step4_charge_per_cycle.png) | Charge per 30 s cycle: 93 % is the idle floor |
| [ppk2-app_10s_window_idle_80-90s.png](ppk2-app_10s_window_idle_80-90s.png) | PPK2 app, 10 s idle window, 6.60 mA |
| [ppk2-app_10s_window_wakeup_5-15s.png](ppk2-app_10s_window_wakeup_5-15s.png) | PPK2 app, 10 s window with one wake-up and burst, 5.90 mA |
| [ppk2-app_1s_window_stm32-awake.png](ppk2-app_1s_window_stm32-awake.png) | PPK2 app, 1 s window, mostly STM32 awake and the start of the burst, 8.16 mA |
| [ppk2-app_1s_window_burst.png](ppk2-app_1s_window_burst.png) | PPK2 app, 1 s window inside the burst: 10 advertising events of ~22.5 mA, 1.31 mA |
| [nrf_Connect_EcoNode.jpeg](nrf_Connect_EcoNode.jpeg) | nRF Connect Scanner during this run: EcoNode, not connectable, packets in three groups ~30 s apart, 101 ms between advertisements, manufacturer data `FFFF 3808 F00A 0000` = 21.04 °C, 28.00 %RH, ADC 0 |

## Conditions

| Item | Setting |
|---|---|
| Firmware | STM32: `optimization/4-ble-beacon` (`c093a1b`), flashed 30 Dec. XIAO: `AmbientIoT_BLE.ino` from the same branch, built for `Seeeduino:nrf52:xiaonRF52840`, reflashed 30 Dec |
| BLE | Non-connectable advertising, name "EcoNode", manufacturer data `FF FF` + T×100 (int16) + RH×100 (uint16) + ADC (uint16), interval 160 × 0.625 ms = 100 ms, 2 s per burst, +4 dBm |
| Supply | PPK2 source meter, 3.3 V, into the Nucleo 3V3 pin |
| Nucleo | SB14 and SB9 open, USB unplugged |
| Recording | 90 s, 100 kS/s |

## Results

| | Unoptimized | Step 1 | Step 2 | Step 3a | **Step 4** |
|---|---|---|---|---|---|
| Average | 9.91 mA | 9.42 mA | 9.00 mA | 6.53 mA | **6.36 mA** (two full cycles) |
| Power at 3.3 V | 32.7 mW | 31.1 mW | 29.7 mW | 21.6 mW | **21.0 mW** |
| Change vs previous | | −5 % | −4.5 % | −27 % | **−0.17 mA (−2.6 %)** |
| Change vs unoptimized | | −5 % | −9 % | −34 % | **−3.55 mA (−36 %)** |

Inside one cycle (mean of the three cycles):

| Phase | Duration | Average | Charge per cycle |
|---|---|---|---|
| Idle: STM32 in STOP2, XIAO polling | 26.97 s | 6.60 mA | 177.9 mC (93 %) |
| STM32 awake | 1.03 s | 9.94 mA | 10.2 mC (5 %) |
| BLE burst | 2.00 s | 1.31 mA | 2.6 mC (1 %) |
| **Whole cycle** | **30.00 s** | **6.36 mA** | **190.7 mC** |

- Wake-ups at 9.676, 39.675 and 69.675 s (29.999 s and 30.000 s apart).
- Each burst starts within 10 ms of the end of the awake window and lasts 2.000 s.
- Advertising: 19–20 events per burst, one every 102–105 ms (100 ms plus the random advertising delay of up to 10 ms the BLE specification adds). Each event is ~1.5 ms wide (three channels), peaks at ~22.5 mA and costs ~23 µC; 20 events cost ~0.46 mC per burst.
- A spike of ~50 mA for 40 µs occurs at the start of each wake-up; its charge (~2 µC) is negligible.

## Interpretation

- **The burst beacon itself is cheap.** The radio adds only ~0.46 mC per 30 s cycle, about 15 µA averaged. Between the advertising events the whole board draws only 1.09 mA.
- **The floor stays at 6.6 mA because the XIAO's CPU never sleeps.** Its `loop()` returns at once when no byte is waiting (`if (Serial1.available() == 0) return;`), so the CPU spins at 64 MHz all the time. The burst shows this by accident: during `delay(2000)` the loop task blocks, the CPU idles, and the current drops from 6.60 to 1.09 mA. **Busy polling costs about 5.5 mA.**
- **The 1.09 mA left during the burst** is mainly the XIAO's UART receiver, which stays on and keeps the high-frequency clock running, plus the STM32 in STOP2, the sensors and the SHT31 LED. Step 5 replaces polling with a pin interrupt and turns the UART off between messages; the merged step 4+5 run of 28 Dec measured a 132 µA floor.
- **The step 4 saving is small (−2.6 %)** because the BLE connection of step 3a also cost little on average (short events every 30 ms), and both sketches share the same polling loop. The floor is ~0.2 mA higher than step 3a's 6.42 mA, within run-to-run variation.
- **The STM32 awake window still costs 3.3 mA above idle** (9.94 − 6.60 mA), the same as in step 3a (3.38 mA). The dense spike train every ~4.2 ms in the awake screenshot is the pin leak into the unpowered ST-LINK, described in the step 3a README. Step 6 removes it by keeping USART2 off.

## Files

| File | Content |
|---|---|
| `step4_burst-beacon_90s.ppk2` | PPK2 recording, 90 s, 100 kS/s |
| `figures/` | Report figures 1–4 |
| `ppk2-app_*.png` | PPK2 app screenshots |
| `nrf_Connect_EcoNode.jpeg` | nRF Connect Scanner screenshot |
