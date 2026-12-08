# Unoptimized baseline power profile, recheck (8 Dec 2026)

Repeat of the [24 Nov baseline](../2026-11-24_unoptimized_baseline/README.md), taken to make sure the baseline was measured with SB14 and SB9 **open**. Report item D3, unoptimized column.

## Report figures

| Figure | File | Average | Max | Charge |
|---|---|---|---|---|
| 10 s window, steady state | [2_steady_state_ppk-20261208T143636_10second.png](2_steady_state_ppk-20261208T143636_10second.png) | **9.91 mA** | 53.87 mA | 99.08 mC |
| 1 s window, steady state | [2_steady_state_ppk-20261208T143636_1second.png](2_steady_state_ppk-20261208T143636_1second.png) | **9.91 mA** | 52.10 mA | 9.91 mC |
| Boot (3 s window, start-up visible in the overview) | [1_boot_unoptimized_baseline.png](1_boot_unoptimized_baseline.png) | 10.87 mA | 53.87 mA | 32.60 mC |

## Conditions

| Item | Value |
|---|---|
| Setup | PPK2 in Ampere Meter mode between the supply and the Nucleo 3V3 pin, common GND ([photo](2026-12-08_ppk2-profiling-setup.jpeg)) |
| Supply | 3.3 V, 100 mA limit |
| Nucleo | SB14 and SB9 open, USB unplugged |
| Load on the 3.3 V rail | STM32L412KB, SHT31 breakout (its green LED is on), soil-moisture sensor (switched by PB1), XIAO nRF52840 |
| STM32 firmware | `AmbientIoT_STM32` at commit `c9dbc3c` (with `HAL_Init()`, which that commit had dropped by accident): sends `Moist=… Temp=… C Hum=… %` ([nRF Connect](2026-12-08_nrf-connect_ppk2-power.jpeg)), 500 ms moisture settle and two 500 ms busy waits, so a cycle of about 1.5 s |
| XIAO firmware | `unoptimized_BLE_full_connection` (connected Nordic UART, one notification per reading) |
| BLE state | Phone connected in nRF Connect, notifications on (`Moist=0.00 Temp=23.90 C Hum=21 %`) |
| Soil probe | In dry air, reads 0 |
| Sampling | 100 kS/s |

## Files

| File | Content |
|---|---|
| `2_steady_state_*_10second.png`, `2_steady_state_*_1second.png` | **Report figures** |
| `2_steady_state_ppk2-20261208T143603.ppk2` | Power Profiler session of the steady-state run |
| `2_steady_state_ppk-20261208T143537.csv.gz` | Steady-state export, 10.0 s (50–60 s into the recording) |
| `1_boot_run_ppk2-20261208T143154.ppk2` | Power Profiler session including the power-up |
| `1_boot_unoptimized_baseline.png`, `1_boot_run_*_1second.png`, `1_boot_run_*_10second.png` | Boot-run windows. The overview strip shows the start-up; the windows themselves cover the first seconds after it |
| `1_boot_run_ppk-20261208T143039.csv.gz` | Boot-run export, 3.0 s (17–20 s into the recording, after the start-up spike) |
| `2026-12-08_ppk2-profiling-setup.jpeg` | Setup photo |
| `2026-12-08_nrf-connect_ppk2-power.jpeg` | nRF Connect during the run |

| `firmware_readout_2026-12-08.bin` | Full 128 KB flash read from the board after the runs (see below). Kept locally, not in git (`*.bin` is ignored) |

CSVs are gzipped; raw `.csv` files are git-ignored. Columns: `Timestamp(ms), Current(uA), D0-D7`.

## Results

Computed from the CSVs (every sample).

| Metric | 8 Dec steady 10 s (**final**) | 8 Dec boot run 3 s | 24 Nov steady 29 s |
|---|---|---|---|
| Average current | **9.91 mA** | 10.87 mA | 11.76 mA |
| Floor (1st percentile) | **7.75 mA** | 7.79 mA | 9.52 mA |
| Median | 8.94 mA | 9.03 mA | 11.04 mA |
| Typical burst peak (events above 20 mA) | **30.6 mA**, every 4.2 ms | 30.7 mA, every 4.2 ms | 32.1 mA, every 4.2 ms |
| Large peaks (events above 35 mA) | median 43.8 mA, 37 events | median 45.1 mA, 75 events | median 42.4 mA, 112 events in 29 s |
| Maximum | 53.87 mA | 53.87 mA | 53.42 mA |
| 100 ms averages | 9.54–10.26 mA | 10.65–11.26 mA | 11.69–11.91 mA |

Average power at 3.3 V: 9.91 mA × 3.3 V ≈ **32.7 mW**.

**Reading the profile:** the same pattern as on 24 Nov. A floor of about 7.8 mA, radio bursts of about 31 mA every 4.2 ms (the BLE connection interval) and occasional peaks of 40–54 mA. The radio part is unchanged; the **floor is about 1.8 mA lower** than on 24 Nov, which accounts for the whole difference in the average. This matches the guide's unoptimized profile (about 10 mA floor with 25–30 mA BLE spikes).

## Firmware check (flash readout)

After the runs the STM32 flash was read with STM32CubeProgrammer v2.24.0 (SWD, hot plug, no reset): `firmware_readout_2026-12-08.bin`, SHA-256 `00c4e96d14f6182a03d032d60932a23dfc18a0b2ccc364a46365e28a373ff91d`, 38,168 bytes used (Debug build). Disassembly matches `AmbientIoT_STM32/Core/Src/main.c` at `c9dbc3c` **with `HAL_Init()`**:

| Check | Found in the readout |
|---|---|
| `main()` start | `HAL_Init()` (sets NVIC priority group 4, `HAL_InitTick(0)`, `HAL_MspInit()`), `SystemClock_Config()`, five `MX_..._Init()` calls, `sht3x_sensor_present(&hi2c1, 0x44)` |
| Main loop | `Read_Sensors()`, `HAL_Delay(500)`, `Transmit_Data()`, `HAL_Delay(500)` |
| `Read_Sensors()` | SHT31 command `0x062C` (clock stretching, high repeatability), PB1 on, `HAL_Delay(500)`, ADC read |
| Format string | `Moist=%.2f Temp=%.2f C Hum=%lu %%\r\n` |

A clean STM32CubeIDE 2.3.0 Debug build of that code (with `HAL_Init()`) is **byte-for-byte identical** to the readout, apart from two 4-byte padding gaps between sections (`0x0800018C` after the vector table, `0x08008F2C` at `_etext`), which the build tool fills with `00` and erased flash reads as `FF`. The figures in this folder therefore come from the code in git. The board was then reflashed with that build (verified) and checked running: tick counter advancing, SHT31 reading 23.92 °C and 20 %RH.

## Caveat: what changed since 24 Nov

Two things changed between the runs, so the 1.8 mA floor difference cannot be put on the solder bridges alone:

1. **The STM32 firmware is different.** On 24 Nov the board ran an older build that sent `ADC=…` (its source was lost). For this run it was reflashed with the code now committed as `c9dbc3c`, which sends `Moist=…` and has different delays.
2. Bridge state on 24 Nov was recorded as open but not photographed.

A closed SB14 with USB unplugged would power the ST-LINK from the 3.3 V rail. That would more likely add several milliamps or more than a steady 1.8 mA, but this has not been measured. Use this run (bridges confirmed open) for the report.
