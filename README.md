# Ambient IoT Project

A low-power, solar-powered sensor node that measures **temperature, humidity and soil moisture** and sends the readings to a smartphone over **Bluetooth Low Energy**.

```
 SHT3x / SHT4x ──I2C──┐
                      ├─► STM32 Nucleo L412KB ──UART (STX..ETX frame)──► Seeed XIAO nRF52840 ──BLE──► Phone
 Soil moisture ──ADC──┘        (sensing)                                   (UART→BLE bridge)
      ▲ GPIO power switch (PB1)
                                        ▲ Nucleo 3V3 pin (SB14 + SB9 open)
 Solar panel ─► BQ25570 PMU ─► Supercap ─► TPS63020 buck-boost (3.3 V) ─┘
```

The build guide is [AmbientIoT.pdf](AmbientIoT.pdf). The team follows it as written: **3.3 V everywhere, ST-LINK disconnected through SB14 / SB9**. This README is the team's single source of truth for **what is done, what comes next, and how we work together** (Scrum).

_Last updated: 2026-12-30._

> **Deadline: Monday 4 January 2027. Deliverable: the project report**, containing the four items in [Report deliverables](#deliverables). The dated plan is in [section 4](#sprint-plan) and [section 6](#6-milestones).

**Quick links:** [Deliverables](#deliverables) · [Latest session](#latest-session) · [Wiring](#wiring) · [Power wiring](#power-wiring) · [SB9 / SB14](#sb9-sb14) · [Roadmap](#2-roadmap-in-steps) · [Backlog](#3-product-backlog) · [Scrum](#4-how-we-run-scrum)

---

## 1. Where we are

### Summary

The **node is optimized end to end.** Six stacked optimization steps (the five of guide section XII plus one of our own) bring the average current at 3.3 V from **9.91 mA to 0.137 mA (−98.6 %, 72× lower)**. The idle floor is **0.130 mA**, against the guide's ~0.6 mA for its optimized profile. The unoptimized node also ran from harvested energy (23 Nov). **Next:** write the report (see [Report deliverables](#deliverables)).

| Version | Branch | Average at 3.3 V | Power | vs unoptimized | Measurement |
|---|---|---|---|---|---|
| Unoptimized (8 Dec) | tag `v1-unoptimized` | 9.91 mA | 32.7 mW | | [2026-12-08](measurements/2026-12-08_unoptimized_baseline/README.md) |
| Step 1: 30 s cycle (`HAL_Delay`) | `optimization/1-duty-cycle` | 9.42 mA | 31.1 mW | −5 % | [v1](measurements/2026-12-21_optimization_v1/README.md) |
| Step 2: STOP2 + RTC wake-up | `optimization/2-stop2` | 9.00 mA | 29.7 mW | −9 % | [v2](measurements/2026-12-21_optimization_v2/README.md) |
| Step 3a: pins to analog before STOP2 | `optimization/3-gpio-leakage` | 6.53 mA | 21.6 mW | −34 % | [v3](measurements/2026-12-21_optimization_v3/README.md) |
| Step 4: BLE burst beacon | `optimization/4-ble-beacon` | 6.36 mA | 21.0 mW | −36 % | [v4](measurements/2026-12-30_optimization_v4/README.md) |
| Step 5: XIAO wake-up interrupt, −4 dBm, DC-DC, LEDs off | `optimization/5-ble-hardware` | 0.266 mA | 0.88 mW | −97.3 % | [v5](measurements/2026-12-30_optimization_v5/README.md) |
| **Step 6: 45 ms active window, USART2 off** | **`optimization/6-active-window`** | **0.137 mA** | **0.45 mW** | **−98.6 %** | [v6](measurements/2026-12-30_optimization_v6/README.md) |

Each branch builds on the previous one and holds the measurements of all earlier steps, so **`optimization/6-active-window` is the complete optimized version** (STM32 in `AmbientIoT_STM32/`, XIAO in `AmbientIoT_BLE/`). The branches are not merged into `main`.

<a id="latest-session"></a>

### Latest sessions

**30 Dec 2026**

| Outcome | Status |
|---|---|
| **Step 4 done: BLE burst beacon** (non-connectable "EcoNode", manufacturer data `FF FF` + T×100 + RH×100 + ADC, 100 ms interval for 2 s every 30 s): **6.36 mA** (−2.6 % vs step 3a). The burst itself is cheap (~0.46 mC per cycle), but the floor stays at 6.60 mA because the XIAO's `loop()` busy-polls its UART. During `delay(2000)` in the burst the current drops to 1.09 mA, so **polling costs ~5.5 mA**. Analysis in [measurements/2026-12-30_optimization_v4/](measurements/2026-12-30_optimization_v4/README.md) | ✅ |
| **Step 5 done: XIAO wake-up interrupt** (the STM32 sends `0xFF`, the XIAO sleeps until then and runs its UART only to read the message), **−4 dBm, DC-DC after `Bluefruit.begin()`, all LEDs off**: **0.266 mA** (−96 % vs step 4). Idle **0.130 mA**; each advertising event 23 → 7 µC. The STM32 awake window (1.04 s, two `HAL_Delay(500)` and the pin leak) became 51 % of the charge. Analysis in [measurements/2026-12-30_optimization_v5/](measurements/2026-12-30_optimization_v5/README.md) | ✅ |
| **Step 6 done (our addition): short STM32 active window**: moisture settle 500 → 10 ms, the 500 ms wait before sending removed, USART2 kept off after boot: **0.137 mA** (−48 % vs step 5, **−98.6 % vs unoptimized**). The active window is 45 ms and 0.10 mC instead of 1.04 s and 4.09 mC; the ~24 mA leak spikes are gone, which **confirms USART2 (PA2/PA15 to the unpowered ST-LINK) as the leak path** of step 3a. Idle is now 88 % of the budget. Analysis in [measurements/2026-12-30_optimization_v6/](measurements/2026-12-30_optimization_v6/README.md) | ✅ |
| Branches: 1–3 pushed (22 Dec); `4-ble-beacon` has 2 local commits; `5-ble-hardware` and `6-active-window` local only. Nothing merged into `main` | 🔵 |
| **SHT31 LED still fitted** (its green power LED is lit in the setup photo); it is part of the 0.130 mA floor. Not desoldered (team decision); its current is not measured separately | ℹ️ |
| The merged step 4+5 test run of 28 Dec (screenshots only, no full `.ppk2`) is superseded by the separate step 4 and step 5 runs | ℹ️ |

**21 Dec 2026**

| Outcome | Status |
|---|---|
| **Tag `v1-unoptimized`** set on `ab7d791` (the 8 Dec baseline firmware, 9.91 mA) and pushed | ✅ |
| **Optimization plan: five stacked steps following guide section XII**, one local branch each, every branch built on the previous one, PPK2 run after each: `optimization/1-duty-cycle` (XII.1), `2-stop2` (XII.2), `3-gpio-leakage` (XII.3, incl. SHT LED), `4-ble-beacon` (XII.4), `5-ble-hardware` (XII.5). The branches are local until the team agrees to push | 🔵 |
| **Step 1 done: 30 s cycle with `HAL_Delay`**: **9.42 mA** vs 9.91 mA unoptimized (−5 %), as the guide predicts, because the CPU stays awake while waiting. The send is one slightly larger BLE connection event (~5 µC). Figures and analysis in [measurements/2026-12-21_optimization_v1/](measurements/2026-12-21_optimization_v1/README.md); nRF Connect on PPK2 power: `Moist=0.00 Temp=22.50 C Hum=26 %` | ✅ |
| **Step 2 done: STOP2 + RTC wake-up every 30 s** (LSE, counter 29): **9.00 mA** (−4.5 % vs step 1, −9.2 % vs unoptimized). STM32 awake ~1.0 s per cycle (+0.59 mA), 8.98 mA while it sleeps (of which ~2.8 mA was a pin leak, removed in step 3a). Analysis in [measurements/2026-12-21_optimization_v2/](measurements/2026-12-21_optimization_v2/README.md). Flash with connect under reset from now on | ✅ |
| **SB9 left closed holds the STM32 in reset on external power** (the XIAO still connects but no data arrives). Check SB14 **and** SB9 open before every PPK2 run | ⚠️ |
| **Step 3a done: all pins to analog before STOP2** (PA9 held high for the XIAO's UART input): **6.53 mA** (−27 % vs step 2, **−34 % vs unoptimized**), 6.42 mA while the STM32 sleeps. The pins were feeding a ~2.8 mA leak, most likely into the unpowered ST-LINK (USART2 / SWD lines), seen as a spike train every ~4.2 ms. **Correction:** that spike train had been read as a 4.2 ms BLE interval in steps 0–2; the BLE interval was 30 ms in all runs. SHT31 LED not desoldered (team decision; to be measured and stated in the report). Analysis in [measurements/2026-12-21_optimization_v3/](measurements/2026-12-21_optimization_v3/README.md) | ✅ |

**24 Nov 2026**

| Outcome | Status |
|---|---|
| nRF Connect showed an empty value although data arrived (visible only in the log). Cause: the XIAO sent each reading as several notifications (default 20-byte packets plus a separate `"\n"` write), so the app showed only the last one, a bare newline. **Fixed in the XIAO sketch**: larger MTU (`configPrphBandwidth(BANDWIDTH_MAX)`) and one write per reading | ✅ |
| nRF Connect screenshot of live data on USB power: `ADC=61.78 Temp=25.46 C Hum=30 %` ([screenshot](docs/nrf-connect/2026-11-24_unoptimized_usb-power.jpeg)) | ✅ |
| SHT readings are plausible (25.46 °C, 30 % RH), so the fitted sensor answers the SHT3x driver (K1 mostly resolved; part marking still to note) | ✅ |
| **Firmware on the board differs from git**: it sends `ADC=…`, the committed `main.c` sends `Moist=…`. Commit the flashed STM32 code (K14) | ⚠️ |
| Node running on buck-boost power from the harvesting chain, Nucleo connected as load; nRF Connect shows `ADC=49.57 Temp=21.87 C Hum=22 %` ([screenshot](docs/nrf-connect/2026-11-24_unoptimized_buck-boost-power.png)) | ✅ |
| Photo of the full setup (harvesting chain + breadboard with the Nucleo as load) ([photo](docs/photos/2026-11-24_full-setup-buck-boost-load.jpeg)) | ✅ |
| Extra red LED removed from the breadboard (would add current to every PPK2 measurement). Earlier photo with the LED kept for reference ([before](docs/photos/2026-11-24_full-setup-buck-boost-load_before-led-removal.jpeg)) | ✅ |
| nRF Connect after the LED removal, on buck-boost power: `ADC=0.00 Temp=22.02 C Hum=22 %` ([screenshot](docs/nrf-connect/2026-11-24_unoptimized_buck-boost-power_adc0.jpeg)) | ✅ |
| **Note: soil moisture reads `ADC=0`** because the probe cannot be placed in soil or water in the lab, so it sits in dry air. Expected for this sensor (low output when dry). The moisture channel is therefore not demonstrated in the screenshots yet; see K5 | ℹ️ |
| Photo of the baseline breadboard on USB power ([photo](docs/photos/2026-11-24_baseline-breadboard-usb.jpeg)). The breakout silkscreen reads **SHT31**, so the SHT3x driver is correct (K1 resolved) | ✅ |
| **First PPK2 profile of the unoptimized node** (3.3 V, phone connected): average **11.82 mA** (repeat run: 11.76 mA), floor **9.5–9.6 mA**, radio bursts about 32 mA every ~4 ms, peaks up to 54 mA. Matches the guide (about 10 mA floor, BLE spikes). Photo of the PPK2 setup, screenshot, gzipped CSVs and analysis in [measurements/2026-11-24_unoptimized_baseline/](measurements/2026-11-24_unoptimized_baseline/README.md) | ✅ |
| nRF Connect screenshot while powered through the PPK2, confirming the BLE connection during the profile ([screenshot](docs/nrf-connect/2026-11-24_unoptimized_ppk2-power.jpeg)) | ✅ |
| **PPK2 report figures captured**: 10 s window ([png](measurements/2026-11-24_unoptimized_baseline/unoptimized_10s-window.png)) and 1 s window ([png](measurements/2026-11-24_unoptimized_baseline/unoptimized_1s-window.png)), both **11.76 mA** average, from one steady-state recording with the phone connected. Session `.ppk2` saved. Repeat run agrees with the first within 0.5 % | ✅ |
| **Course code reviewed.** The course `IoT_test` (STM32, STOP2 + RTC every ~31 s) and `optimized_BLE_burst_beaconing` (XIAO burst beacon) together form a complete optimized node for our pins and SHT31. `IoT_test` is the same project that was deleted in `cfe9ed4`. Both are now in the repo **unchanged** as `AmbientIoT_STM32_optimized/` and `optimized_BLE_burst_beaconing/`, each with a README listing what the code does and its known issues (2 s busy wait every cycle, DC-DC enabled before the BLE stack starts, no SHT31 CRC check). Plan: measure them unchanged first, then fix one issue at a time and measure again (PB-50, PB-51) | ✅ |
| **BAT_OK thresholds measured** with the bench supply on VBAT (200 mA limit) instead of the supercap: **turn-on between 2.96 V and 2.98 V** when rising (off at 2.96 V, on at 2.98 V); **turn-off between 2.80 V and 2.70 V** when falling (still on at 2.80 V, off at 2.70 V). The gap of about 0.2–0.28 V is the intended hysteresis. Matches the guide (~3.0 V on, ~2.8 V off) | ✅ |

**23 Nov 2026**

| Outcome | Guide section | Status |
|---|---|---|
| SB14 / SB9 rework confirmed good; node runs from external 3.3 V on the 3V3 pin | IX | ✅ |
| TPS63020 buck-boost set to **3.3 V** (bridge T2) and powering the Nucleo 3V3 pin | X.1–X.3 | ✅ |
| Supercap + BQ25570 PMU connected (buck-boost EN on BAT_OK) | X.4 | ✅ |
| Solar panel connected, **harvesting confirmed** (supercap charging) | X.5 | ✅ |
| **Sensor data received on the phone** with the node powered from the buck-boost | X | ✅ |
| BAT_OK cut-out: load switched off when the supercap drained below ~2.8 V | X.5 | ✅ |
| BAT_OK auto-restart: load back on at ~3 V | X.5 | ✅ measured 24 Nov (2.96–2.98 V) |
| Power wiring documented: team hand sketch and a clean diagram ([Power wiring](#power-wiring)) | – | ✅ |
| Photo of the harvesting chain (solar, PMU, supercap, buck-boost) | – | ✅ taken **without the load connected**; VOUT not yet checked with a multimeter (taken outside the lab) |
| Photo with the Nucleo connected as load, nRF Connect screenshot on buck-boost power | – | ✅ done 24 Nov |

<a id="deliverables"></a>

### Report deliverables (due Mon 4 Jan 2027)

| # | Report item | Unoptimized | Optimized | Where it lives in the repo |
|---|---|---|---|---|
| D1 | **Final code, STM32 and BLE** | ✅ Tag `v1-unoptimized` (`ab7d791`, 8 Dec baseline) | ✅ Tag `v2-optimized` on `optimization/6-active-window` (STM32 `AmbientIoT_STM32/`, XIAO `AmbientIoT_BLE/`) | Git tags `v1-unoptimized` and `v2-optimized`; folders in [section 5](#5-repository-layout) |
| D2 | **Pictures of each hardware setup** | ✅ Harvesting chain photographed without load ([photo](docs/photos/2026-11-23_pmu-setup-no-load.jpeg)). Full setup with the Nucleo as load ✅ ([24 Nov](docs/photos/2026-11-24_full-setup-buck-boost-load.jpeg)). USB breadboard ✅ ([24 Nov](docs/photos/2026-11-24_baseline-breadboard-usb.jpeg)). PPK2 profiling setup ✅ ([24 Nov](docs/photos/2026-11-24_ppk2-profiling-setup.jpeg)); it also covers the external 3.3 V supply setup. **All unoptimized setups photographed** | ✅ Optimized setup on the PPK2 ([30 Dec](measurements/2026-12-30_optimization_v6/2026-12-30_ppk2-profiling-setup_optimized.jpeg)), same hardware as the 8 Dec PPK2 setup, SHT31 LED still fitted | `docs/photos/`: (a) baseline breadboard on USB, (b) external 3.3 V with SB14/SB9 open, (c) supercap + buck-boost, (d) PMU + solar chain, (e) PPK2 profiling setup, (f) optimized setup (e.g. SHT LED removed) |
| D3 | **Final power profiles (PPK2 screenshots)** | ✅ Final run 8 Dec: avg **9.91 mA**, floor 7.75 mA, max 53.9 mA, bridges confirmed open ([analysis](measurements/2026-12-08_unoptimized_baseline/README.md)). The 24 Nov run (11.76 mA) is superseded | ✅ Step 6, 30 Dec: avg **0.137 mA**, idle 0.130 mA, peaks ~10 mA. All four guide views (10 s window, 1 s in STOP2, 1 s active sensing, 1 s BLE burst), full `.ppk2` and report figures ([analysis](measurements/2026-12-30_optimization_v6/README.md)). Every intermediate step 1–5 measured the same way | `measurements/`: unoptimized 10 s and 1 s windows; optimized 10 s window, 1 s in STOP2, 1 s active sensing, 1 s BLE burst (guide section XII figure list). Keep the `.ppk`/`.csv` next to each screenshot |
| D4 | **Pictures of the data in nRF Connect** | ✅ USB-power screenshot ✅ ([24 Nov](docs/nrf-connect/2026-11-24_unoptimized_usb-power.jpeg)). Buck-boost-power screenshots ✅ ([with LED](docs/nrf-connect/2026-11-24_unoptimized_buck-boost-power.png), [after LED removal, ADC=0](docs/nrf-connect/2026-11-24_unoptimized_buck-boost-power_adc0.jpeg)). PPK2-power screenshot ✅ ([24 Nov](docs/nrf-connect/2026-11-24_unoptimized_ppk2-power.jpeg)). From the tagged `v1-unoptimized` code on PPK2 power ✅ ([8 Dec](measurements/2026-12-08_unoptimized_baseline/2026-12-08_nrf-connect_ppk2-power.jpeg)) | ✅ Scanner screenshots of the beacon's manufacturer data for steps 4, 5 and 6 ([step 6](measurements/2026-12-30_optimization_v6/nrf_Connect_EcoNode.jpeg): `FFFF 5C08 8C0A 0000` = 21.40 °C, 27.00 %RH, ADC 0). Soil moisture reads 0 in every screenshot (probe in dry air, K5) | `docs/nrf-connect/`: connected UART notifications (unoptimized); scanner showing the beacon's manufacturer data (optimized) |

"Final" means taken from the tagged code: every screenshot and profile note records the firmware commit it came from. The code currently in the repo is what ran on 23 Nov; any fix made before tagging `v1-unoptimized` needs a quick re-check on hardware.

### Done

| Step | What | Evidence in the repo |
|---|---|---|
| Project setup | Repository created from template, plan written | `d1de8d3`, `5534ef4` |
| Project setup | Old project removed (with committed build output and `.DS_Store`), clean STM32CubeIDE project added, `.gitignore` added | `cfe9ed4`, `3f11af0`, `a0b05fa` |
| STM32 baseline | CubeMX project for the **STM32L412KB**: MSI 4 MHz, I2C1 (PB6/PB7), ADC1 ch. 9 on PA4, USART1 (PA9/PA10) to the XIAO and USART2 (VCP, PA2/PA15) at 115200 8N1, PB1 as soil-sensor power switch, LSE enabled | `AmbientIoT_STM32/AmbientIoT.ioc`, `Core/Src/main.c` |
| STM32 baseline | SHT3x I2C driver with **CRC-8 checking** on both words, one-shot measurement with clock stretching | `Core/Src/sht3x.c` |
| STM32 baseline | Measurement loop: read SHT, power the moisture sensor, wait, read ADC, power it off, then send an `0x02 <text> 0x03` frame on USART1 | `Core/Src/main.c` |
| BLE baseline | XIAO nRF52840 sketch: advertises as `IoT_Node`, Nordic UART service, STX/ETX state machine on `Serial1`, forwards each frame to the phone, overflow guard | `unoptimized_BLE_full_connection/unoptimized_BLE_full_connection.c.ino` |
| Verification | Baseline verified by the team: STM32 → XIAO → phone working on USB power | team report; screenshots still to commit (D4) |
| Hardware | SB14 and SB9 desoldered and re-soldered with wires + pin headers (after a first attempt that was not correct); confirmed working on 23 Nov | see [SB9 / SB14](#sb9-sb14) |
| Power chain | 3.3 V buck-boost, supercap, BQ25570 PMU and solar panel connected; harvesting confirmed; sensor data on the phone from buck-boost power; BAT_OK cut-out below ~2.8 V seen (23 Nov); thresholds measured, on at 2.96–2.98 V and off between 2.80 and 2.70 V (24 Nov) | `docs/photos/2026-11-23_pmu-setup-no-load.jpeg`, `docs/photos/2026-11-23_power-wiring-sketch.jpeg` |
| Documentation | Signal wiring, power wiring and power / solder-bridge diagrams | `docs/wiring.svg`, `docs/power-wiring.svg`, `docs/power-and-solder-bridges.svg` |

### Not done yet

| Area | Status |
|---|---|
| Unoptimized report evidence | ✅ Complete: code tagged `v1-unoptimized`, photos, nRF Connect screenshots, PPK2 10 s and 1 s windows |
| Calibration evidence | Soil-moisture calibration and a reference-thermometer check not recorded |
| Optimized firmware | ✅ Six stacked steps measured, 0.137 mA; tagged `v2-optimized`; setup photographed |
| Report (due 4 Jan 2027) | Not started |

> **Note:** the course reference code (`wetransfer_ambient-iot-source-code_2026-09-11_0745/`) was reviewed on 24 Nov. Its optimized STM32 project and XIAO sketch are now in `AmbientIoT_STM32_optimized/` and `optimized_BLE_burst_beaconing/`, unchanged. Its unoptimized code is **not** used: our own unoptimized code is already measured, and the course version never switches the soil sensor off (writes `GPIOA` instead of `GPIOB`) and has the nRF Connect newline problem we fixed in the XIAO sketch.

### Known issues in the current code

Found by reading `main.c`, `sht3x.c` and the XIAO sketch. The code works end to end, but these are still present in the committed source (unchanged since commit `a0b05fa`). If you already fixed any of them locally, commit the fix and strike it here.

| # | Issue | Where |
|---|---|---|
| K1 | ~~Sensor model~~ **Resolved 24 Nov**: the breakout is an Adafruit **SHT31** (silkscreen, [photo](docs/photos/2026-11-24_baseline-breadboard-usb.jpeg)) and returns plausible values, so the SHT3x driver is correct. The guide's SHT40 is not used; mention this in the report | `sht3x.c`, `main.c` |
| K2 | **Sensor read result is ignored.** `Read_Sensors()` discards the `bool` return value of the SHT read, so a failed or CRC-failed read sends stale/zero data with no error | `main.c:83` |
| K3 | **`printf` goes nowhere.** `__io_putchar` is not implemented, so the "SHT31 found / not found" message and any debug output is lost. Retarget to USART2 behind a `DEBUG` macro | `main.c:183`, `syscalls.c` |
| K4 | **Humidity sent as an integer %** (driver returns whole percents), while temperature has 0.01 °C resolution | `sht3x.c:20` |
| K5 | **Soil moisture is uncalibrated.** It is sent as `raw / 4095 × 100`, which is not a real moisture percentage. Needs a dry/wet calibration. **Note (24 Nov):** in the lab the probe cannot be put in soil or water, so it reads `ADC=0` (dry air) in the screenshots. For the report, explain this, or dip the probe in a cup of water once to show the channel responds | `main.c:103` |
| K6 | **ADC is not calibrated** (`HAL_ADCEx_Calibration_Start` is never called) and the sample time is the minimum 2.5 cycles, probably too short for the soil sensor's output impedance | `main.c:320` |
| K7 | **Payload is a labelled text string** (`Moist=… Temp=… C Hum=… %\r\n`, about 38 bytes) instead of the guide's `31.8,45.0,324`. It carries a `\r\n` inside the frame and the XIAO adds another `\n`; at the default BLE MTU (20 data bytes) it can arrive on the phone in two notifications. The **XIAO side is fixed** (24 Nov: trailing `\r\n` stripped, one notification per reading). The STM32 side still sends the `\r\n`; the optimized beacon needs a compact binary format (PB-17) | `main.c:117` |
| K8 | **Loop period is about 2 s, not the guide's 5 s.** `HAL_Delay(1000)` moisture settle plus `HAL_Delay(1000)` loop delay. The guide's unoptimized profile assumes a cycle every 5 s; set it to 5 s (or note the real value) before the baseline PPK2 profile | `main.c:93,204` |
| K9 | **XIAO sketch**: TX power is `+4 dBm` (optimized target is `-4 dBm`), the file is named `*.c.ino`, and the `loop()` busy-polls the UART | `*.ino` |
| K10 | `Error_Handler()` spins forever with interrupts off. Fine for development, but a hang is silent in the field | `main.c` |
| K11 | Setting GPIOA to analog before sleep (once we add STOP2) also disables **SWD pins PA13/PA14**. Write a reflash recovery procedure first | future |
| K12 | `AmbientIoT Debug.launch` contains an absolute path from one member's PC (`C:\Users\…\Desktop\…`). Make it portable or stop tracking it | `AmbientIoT_STM32/` |
| K13 | `convert_temperature()` returns `uint32_t` for a signed value; works with GCC but is fragile. Make it `int32_t` | `sht3x.c:11` |
| K14 | ~~Flashed STM32 source lost~~ **Resolved 8 Dec**: the code flashed for the 8 Dec baseline is in git as `c9dbc3c` (label `Moist=`, 500 ms moisture settle, `HAL_Delay(500)` after reading and after sending, so a cycle of about 1.5 s). That commit had accidentally deleted `HAL_Init()`, without which the firmware stops in `Error_Handler()` during clock setup; the line is restored. The earlier `ADC=` build measured on 24 Nov is superseded | `main.c` |

<a id="wiring"></a>

### Wiring

Breadboard wiring for the baseline (guide section II, checked against `AmbientIoT.ioc`). Full sketch: [docs/wiring.svg](docs/wiring.svg).

![Signal wiring](docs/wiring.svg)

| Component | Pin | Nucleo pin | STM32 pin | Function |
|---|---|---|---|---|
| SHT sensor | VIN | 3V3 | n/a | 3.3 V supply |
| SHT sensor | GND | GND | n/a | Ground |
| SHT sensor | SDA | D4 | PB7 | I2C1_SDA |
| SHT sensor | SCL | D5 | PB6 | I2C1_SCL |
| Soil moisture | VCC | D6 | PB1 | GPIO output, **High = sensor on**, Low = off |
| Soil moisture | DATA | A3 | PA4 | ADC1_IN9 |
| Soil moisture | GND | GND | n/a | Ground |
| XIAO | RX (D7) | D1 | PA9 | USART1_TX, STM32 → XIAO |
| XIAO | TX (D6) | D0 | PA10 | USART1_RX, XIAO → STM32 |
| XIAO | 3V3 | 3V3 | n/a | **Only when the XIAO is not powered by its own USB-C** |
| XIAO | GND | GND | n/a | Common ground (always) |
| PC (debug) | USB | n/a | PA2 (TX) / PA15 (RX) | USART2 via ST-LINK virtual COM port, no wiring. The guide says PA3; the board's `.ioc` uses PA15 |

Rules: all grounds common; never join the 3V3 rails of two USB-powered boards (regulator contention); check every wire with a multimeter before power-up; never power over USB while an external supply is connected.

<a id="power-wiring"></a>

### Power wiring (harvesting chain)

Guide section X, as built on 23 Nov 2026. Clean diagram: [docs/power-wiring.svg](docs/power-wiring.svg). Team hand sketch: [docs/photos/2026-11-23_power-wiring-sketch.jpeg](docs/photos/2026-11-23_power-wiring-sketch.jpeg). Photo (load not connected): [docs/photos/2026-11-23_pmu-setup-no-load.jpeg](docs/photos/2026-11-23_pmu-setup-no-load.jpeg).

![Power wiring](docs/power-wiring.svg)

| From | Pin | To | Pin | Purpose |
|---|---|---|---|---|
| Solar panel | V+ | BQ25570EVM | VIN, J1 pin (same net as J2 screw terminal) | Harvester input |
| Solar panel | V− | BQ25570EVM | GND, J3 pin | Input return |
| Supercap | + | BQ25570EVM | VBAT, J7 pin (same net as J8 screw terminal) | Storage (≤ 4.1 V before connecting) |
| Supercap | − | BQ25570EVM | GND | Ground |
| BQ25570EVM | VBAT | TPS63020 | VIN | Buck-boost input from the supercap |
| BQ25570EVM | GND | TPS63020 | GND | Ground |
| BQ25570EVM | BAT_OK (J13) | TPS63020 | EN | Switches the load off below ~2.8 V, back on at ~3 V |
| TPS63020 | VOUT (3.3 V, T2 closed) | Nucleo | 3V3 | Load supply (SB14 + SB9 open, USB unplugged) |
| BQ25570EVM | GND | Nucleo | GND | Common ground |

EVM connectors (TI bq25570EVM user guide, Table 1): each input has a pin header and a screw terminal on the same net, J1/J2 for VIN and J7/J8 for VBAT. We use the pin headers with female jumper wires. All EVM GND terminals are one common ground. PMU jumpers: JP4 80% → VOC_SAMP (MPPT on), JP2 /EN → GND (harvester on), JP3 VOUT_EN → VSTOR. The sensors and the XIAO stay wired to the Nucleo as in [Wiring](#wiring), with the XIAO powered from the Nucleo 3V3 pin.

<a id="sb9-sb14"></a>

### SB9 / SB14 (Nucleo solder bridges)

To run from 3.3 V we disconnect the power-hungry on-board ST-LINK by opening two solder bridges (guide section IX). Sketch of both modes and the harvesting chain: [docs/power-and-solder-bridges.svg](docs/power-and-solder-bridges.svg).

![Power modes and solder bridges](docs/power-and-solder-bridges.svg)

| Bridge | What it connects | Why we open it |
|---|---|---|
| **SB14** | Board 3V3 to the ST-LINK programmer | Cuts the power-hungry ST-LINK |
| **SB9** | ST-LINK reset line to the MCU NRST | Stops the MCU being held in permanent reset |

| Mode | SB14 / SB9 | Power source |
|---|---|---|
| Flashing, debugging, USB baseline | **Closed** (jumpers on the headers) | USB |
| External 3.3 V, harvesting chain, PPK2 profiling | **Open** (no jumpers) | 3.3 V on the 3V3 and GND pins |

**Status:** the first soldering was not correct, so both bridges were redone. The rework was **confirmed good on 23 Nov 2026** (node ran from external 3.3 V and from the harvesting chain).

**Golden rule:** never power over USB while the external supply is connected. To reflash: disconnect the external supply, fit both jumpers, connect USB; when done, remove USB and both jumpers. If the board misbehaves, suspect these joints first (bad SB9 = resets or stuck reset; bad SB14 = no or unstable power in USB mode), then check supply + on 3V3 and − on GND.

---

## 2. Roadmap in steps

Each step has a goal and a **gate**: we only call it finished when the gate is met.

| Step | Goal | Status | Gate (done when…) |
|---|---|---|---|
| **0. Setup** | Rules agreed, scope known | 🟡 | Deadline and deliverables known ✅. Roles and sprint rhythm accepted (PB-02). Kit inventory done |
| **1. Baseline code** | Unoptimized STM32 + XIAO firmware written | ✅ Done | Code committed |
| **2. Baseline on hardware** | Real data on a phone | ✅ Done | Temperature, humidity and moisture reach the phone |
| **3. External power and harvesting** | Run from supercap + PMU + solar at 3.3 V | ✅ Done 23–24 Nov | Node runs from the chain, data on phone ✅; cut-out ✅, restart ✅ (thresholds measured); chain photo ✅, photo with load ✅ |
| **4. Unoptimized evidence** | Report items for the unoptimized version | ✅ Done 8–21 Dec (K2, K8 not fixed) | K1, K2, K8 fixed; code tagged `v1-unoptimized`; setup photos; nRF Connect screenshots; PPK2 10 s + 1 s screenshots at 3.3 V (expected about 10 mA floor, 25–30 mA BLE spikes) |
| **5. STM32 optimization** | Low-power MCU | ✅ Done 21–30 Dec (steps 1, 2, 3a, 6) | STOP2 + RTC 30 s cycle, GPIO analog before sleep, no active waits; floor drop measured on PPK2 |
| **6. BLE optimization** | Burst beacon, optimized evidence | ✅ Done 30 Dec (steps 4, 5); tagged `v2-optimized` | Burst beacon, -4 dBm, DC-DC, LEDs off; code tagged `v2-optimized`; PPK2 screenshots (about 0.6 mA floor, about 12 mA peaks every 30 s) and nRF Connect screenshots committed |
| **7. Report** | Deliver | ⬜ | Report with D1–D4 submitted by **Mon 4 Jan 2027** |

```
[1 Code] → [2 On hardware] → [3 Ext. power + harvesting ✅] → [4 Unoptimized evidence] → [5 STM32 opt.] → [6 BLE opt.] → [7 Report]
```

### Next steps (in order)

1. ~~**Tag `v1-unoptimized`**~~ Done 21 Dec on `ab7d791`.
2. **Agree the Scrum roles and hold Sprint Planning for Sprint 2** (section 4).
3. **Confirm the SHT part**, stop silent failures (K1, K2, K3) and **set the loop to 5 s** (K8), so the baseline matches the guide.
4. **Freeze and tag `v1-unoptimized`**, then capture the unoptimized evidence: baseline photo, nRF Connect screenshots, PPK2 10 s and 1 s windows at 3.3 V / 100 mA.
5. ~~**Optimization in stacked steps**~~ Done 21–30 Dec: steps 1–6, from 9.91 to **0.137 mA**. Branch `optimization/6-active-window` is the final optimized version.
6. ~~**Tag `v2-optimized`**~~ Set 30 Dec on the tip of `optimization/6-active-window` (local). Push branches 4–6 and the tag when the team agrees (not merged into `main`).
7. ~~**Photo of the optimized setup**~~ Done 30 Dec ([photo](measurements/2026-12-30_optimization_v6/2026-12-30_ppk2-profiling-setup_optimized.jpeg)).
8. _Optional, for the report discussion:_ measure the SHT31 board alone (unplug its VIN during an idle PPK2 recording); show the moisture channel once (probe in water, nRF Connect screenshot, K5); run the optimized node on the harvesting chain (PB-49).
9. **Write the report** (PB-39).

---

## 3. Product backlog

The backlog is the single ordered list of everything left to do. **Top = do first.** Items are **not assigned** here: people pull items during Sprint Planning. Sizes are rough (S about half a day, M about a day, L several days). The **Report** column says which deliverable an item feeds.

Legend: Status ⬜ todo, 🔵 in progress, ✅ done, ➖ dropped.

### Setup and process

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-01 | Confirm course deadline and deliverables. _Done: 4 Jan 2027, report with D1–D4_ | 0 | S | – | ✅ |
| PB-02 | Agree team roles (PO, Scrum Master), meeting slot, chat channel (section 4) | 0 | S | – | ⬜ |
| PB-03 | Inventory the kits: who holds what, bench booking; **check lab access over the Christmas break** | 0 | S | – | ⬜ |
| PB-04 | Create the GitHub Project board and issue labels; move this backlog into issues | 0 | S | – | ⬜ |
| PB-05 | Add `measurements/`, `docs/photos/`, `docs/nrf-connect/`; add a measurement note template (supply, interval, firmware commit, bridge state) | 0 | S | D2–D4 | ⬜ |

### Baseline (Steps 1–2)

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-09 | Wire the breadboard per the guide table and verify with a multimeter | 2 | M | – | ✅ |
| PB-10 | Verify CubeMX settings against the guide and flash the STM32 | 2 | M | – | ✅ |
| PB-11 | Flash the XIAO sketch; confirm BLE data in nRF Connect | 2 | M | – | ✅ |

### External power and harvesting (Step 3)

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-27 | Desolder SB14 and SB9, add flying wires and headers (open = external 3.3 V, closed = USB). Redone once; confirmed good 23 Nov | 3 | M | D2 | ✅ |
| PB-28 | TPS63020 buck-boost: headers, only the 3.3 V bridge (T2) closed, VOUT 3.3 V for VIN 5 V down to 2 V | 3 | M | D2 | ✅ |
| PB-29 | Supercap (4 V max, 1 A limit) + buck-boost powering the node; data on phone | 3 | M | D2, D4 | ✅ |
| PB-30 | BQ25570EVM PMU: cap on VBAT/GND below 4.1 V, buck-boost EN to BAT_OK, JP4 / JP2 / JP3 set | 3 | L | D2 | ✅ |
| PB-31a | Solar panel on PMU VIN (J1) / GND (J3); harvesting confirmed | 3 | S | D2 | ✅ |
| PB-31b | Brown-out test, cut-out: drain under about 2.8 V, load disconnects. Verified 23 Nov | 3 | S | – | ✅ |
| PB-31c | Brown-out test, restart: node restarts on its own at about 3 V. Measured 24 Nov with the bench supply on VBAT: on at 2.96–2.98 V (rising), off between 2.80 and 2.70 V (falling) | 3 | S | – | ✅ |
| PB-48 | **Photos and screenshots of the harvesting chain**: chain without load ✅ and hand sketch ✅ committed. Photo with the Nucleo as load ✅, extra LED removed ✅ and nRF Connect screenshots on buck-boost power ✅ (24 Nov). External 3.3 V setup is covered by the PPK2 setup photo | 3 | S | D2, D4 | ✅ |

### Unoptimized evidence (Step 4)

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-06 | Confirm which SHT part is fitted (K1): **SHT31** (silkscreen), SHT3x driver works | 4 | S | D1 | ✅ |
| PB-07 | Check the read result in `Read_Sensors()` (K2); keep humidity resolution (K4) | 4 | S | D1 | ⬜ |
| PB-08 | Retarget `printf` to USART2 behind a `DEBUG` macro (K3) | 4 | S | D1 | ⬜ |
| PB-12 | ADC calibration call and longer sample time (K6) | 4 | S | D1 | ⬜ |
| PB-13 | Soil moisture calibration: raw ADC in dry air and in water, define the percentage mapping (K5). Probe cannot be wetted in the lab (reads 0 in dry air); needs a cup of water or a soil sample | 4 | M | D1 | ⬜ |
| PB-14 | Set the loop to the guide's 5 s cycle (K8); rename the sketch to `.ino` (K9) | 4 | S | D1 | ⬜ |
| PB-16 | **Tag `v1-unoptimized`** (STM32 project + XIAO sketch) after a re-check on hardware. _Done 21 Dec on `ab7d791`_ | 4 | S | D1 | ✅ |
| PB-42 | **Photos**: baseline breadboard (USB) and PPK2 profiling setup. Both taken 24 Nov | 4 | S | D2 | ✅ |
| PB-43 | **nRF Connect screenshots** of the unoptimized data (connected, UART notifications, plausible values). USB, buck-boost and PPK2-power screenshots taken 24 Nov; retake from `v1-unoptimized`. _Retaken 8 Dec from the tagged code on PPK2 power_ | 4 | S | D4 | ✅ |
| PB-15 | PPK2 in series with the bench supply: **3.3 V, 100 mA limit**, Ampere Meter mode, PPK2 VIN to supply +, VOUT to the Nucleo **3V3** pin, common GND, SB14/SB9 open, USB unplugged | 4 | S | – | ✅ |
| PB-44 | **PPK2 unoptimized profile**: redone 8 Dec with SB14/SB9 confirmed open and the committed firmware: 10 s and 1 s windows, `.ppk2` sessions, gzipped CSVs and conditions in [measurements/2026-12-08_unoptimized_baseline/](measurements/2026-12-08_unoptimized_baseline/README.md). Avg **9.91 mA**, floor 7.75 mA. The 24 Nov run (11.76 mA, older firmware) is kept for reference only | 4 | M | D3 | ✅ |

### STM32 optimization (Step 5)

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-17 | **Payload contract**, taken from the course code: STM32 → XIAO sends `0xFF` wake byte, 10 ms pause, then `STX` + CSV `T,H,ADC` + `ETX`; XIAO → phone sends 8 bytes of manufacturer data `FF FF` + int16 T×100 + uint16 RH×100 + uint16 raw ADC, little-endian. Documented in [optimized_BLE_burst_beaconing/README.md](optimized_BLE_burst_beaconing/README.md) | 5 | S | D1 | ✅ |
| PB-18 | RTC wake-up (LSE, 1 Hz wake-up clock, counter 30, interrupt enabled) and STOP2 sleep. **Course code imported** into `AmbientIoT_STM32_optimized/` (24 Nov); still to flash and check on hardware. _Implemented in our own project in step 2 (counter 29, 30.000 s measured)_ | 5 | L | D1 | ✅ |
| PB-19 | Remove active waits, keep only what sensors need (about 15 ms SHT, about 10 ms moisture settle); put all GPIO to analog before sleep, re-init after wake. _Steps 3a and 6: pins analog before STOP2; active window 45 ms (15 ms SHT31, 10 ms moisture settle)_ | 5 | M | D1 | ✅ |
| PB-20 | Write the SWD recovery procedure (K11) in `docs/` before enabling GPIO analog mode | 5 | S | – | ⬜ |
| PB-21 | Verify STOP2 over many cycles: clocks restored, peripherals re-initialised, no hang | 5 | M | – | ⬜ |
| PB-24 | Desolder the SHT breakout LED; check the XIAO LEDs. _SHT31 LED not desoldered (team decision); XIAO LEDs off in step 5_ | 5 | S | D2 | ➖ |
| PB-50 | **Fix the course STM32 code**, one change per commit, PPK2 run after each: (1) `HAL_Delay(2000)` at boot only, not every cycle; (2) use our CRC-checked `sht3x.c` and handle read errors; (3) de-initialise USART2 before sleep. _Superseded: our own project was optimized instead of the course code; USART2 kept off in step 6_ | 5 | M | D1, D3 | ➖ |

### BLE optimization and optimized evidence (Step 6)

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-22 | XIAO **burst beacon** sketch: `0xFF` wake byte interrupt, payload into Manufacturer Specific Data, advertise every 100 ms for 2 s, then stop radio and sleep. **Course sketch imported** into `optimized_BLE_burst_beaconing/` (24 Nov); still to flash and check. _Our own sketch in `AmbientIoT_BLE/`, steps 4–5_ | 6 | L | D1 | ✅ |
| PB-23 | XIAO hardware settings: TX power -4 dBm, DC-DC enabled, all LEDs off (K9). In the course sketch, but the DC-DC call likely has no effect (see PB-51). _Step 5_ | 6 | S | D1 | ✅ |
| PB-51 | **Fix the course XIAO sketch**: move `sd_power_dcdc_mode_set()` after `Bluefruit.begin()`; compare PPK2 radio peaks before and after. _Step 5: DC-DC enabled after `Bluefruit.begin()`; event charge 23 → 7 µC (with −4 dBm)_ | 6 | S | D1, D3 | ✅ |
| PB-25 | Profile after each change (STOP2, then beaconing, then LED removal) so each gain is attributed; commit every run under `measurements/`. _Every step 1–6 measured, one folder each under `measurements/`_ | 5–6 | M | D3 | ✅ |
| PB-26 | Confirm the phone receives the beacon reliably (2 s window, several phones) | 6 | M | D4 | ⬜ |
| PB-45 | **Tag `v2-optimized`** (STM32 project + XIAO sketch). _Set 30 Dec (local, not pushed)_ | 6 | S | D1 | ✅ |
| PB-46 | **PPK2 optimized profile** at 3.3 V: screenshots of the 10 s window, 1 s in STOP2, 1 s active sensing, 1 s BLE burst + exports + note (expected about 0.6 mA floor, about 12 mA peaks every 30 s). _Step 6, 30 Dec: 0.137 mA, all four views_ | 6 | M | D3 | ✅ |
| PB-47 | **nRF Connect screenshots** of the optimized beacon (scanner, manufacturer data) and **photo** of the optimized setup. _nRF Connect screenshots ✅ (steps 4–6); setup photo still to take_. _Setup photo taken 30 Dec_ | 6 | S | D2, D4 | ✅ |
| PB-49 | _Recommended:_ run the optimized node on the harvesting chain and show it sustains itself (supercap voltage over time). Strong result for the report | 6 | M | D2 | ⬜ |

### Report (Step 7)

| ID | Item | Step | Size | Report | Status |
|---|---|---|---|---|---|
| PB-37 | Review the known-issues list: every item fixed or explicitly accepted | 7 | S | D1 | ⬜ |
| PB-38 | Comparison table: unoptimized vs optimized (floor, peaks, average current) from the PPK2 runs. _Table in [section 1](#summary) and figure 3 of each step's folder_ | 7 | M | D3 | ✅ |
| PB-39 | **Report**: code (D1), setup photos (D2), PPK2 screenshots (D3), nRF Connect screenshots (D4), with short explanations. Everyone writes their own area, one person assembles. Outline by 13 Dec, full draft by 20 Dec, final by 30 Dec | 7 | L | all | ⬜ |
| PB-40 | Verify a fresh clone of both tags builds and flashes | 7 | S | D1 | ⬜ |

### Optional / dropped

| ID | Item | Status |
|---|---|---|
| PB-32 | Energy budget (average current, supercap runtime `t = C × dV / I_avg`) for the report discussion | ⬜ optional |
| PB-33 | Python `bleak` decoder + logger for the beacon | ⬜ optional |
| PB-34 | Plot of logged data | ⬜ optional |
| PB-35 | Phone app or web page | ➖ dropped (not a deliverable) |
| PB-36 | 24 h unattended solar run | ➖ dropped (not a deliverable); PB-31c and PB-49 cover it |

---

## 4. How we run Scrum

This is a small university team on a fixed deadline with shared hardware, so we use a **light Scrum**: a visible ordered backlog, short feedback loops and honest "done". Everything below is a proposal to be accepted or changed in the first meeting (PB-02).

### Roles

| Role | Who | Responsibility |
|---|---|---|
| Product Owner | _TBD_ | Owns the backlog order and what "done" means for the report. Final say on priority |
| Scrum Master | _TBD (rotate each sprint)_ | Runs the events, removes blockers, books bench time, keeps this README current |
| Developers | _everyone_ | Pull items from the sprint backlog, build, test, review each other's work |

Nobody is a fixed "owner" of an area. Because hardware is shared, **anyone may pick any item**, and we pair up on bench work.

### Cadence

- **Sprint length:** 1 week, Monday to Sunday. The last sprint covers the Christmas break and is for writing only.
- **Sprint Planning (start of sprint, about 45 min):** PO proposes a **Sprint Goal**, the team pulls items from the top of the backlog until it is realistic, and notes who needs the bench and when.
- **Daily check-in:** 10 min in person on bench days, or an async post in the team chat: *what I finished, what I do next, what blocks me*. Hardware blockers are raised immediately.
- **Sprint Review (end of sprint, about 30 min):** demo the increment on the real hardware or show the measurement; update the tables in this README.
- **Retrospective (about 20 min):** one thing to keep, one to change.

### Definition of Done

- It meets its acceptance criteria and was **tested on the real hardware** where it touches hardware.
- The change went through a **pull request reviewed by one other member** and merged to `main`; `main` always builds.
- Measurements, screenshots and photos are committed in the folder listed in [Report deliverables](#deliverables), with a one-line note (supply, interval, firmware commit, bridge state).
- Pinout or wiring changes are reflected in the `.ioc` and the pin table.
- This README is updated.

<a id="sprint-plan"></a>

### Sprint plan

**Hardware work should be finished before the Christmas break** (campus and lab access may be limited; check in PB-03). After that only writing is left.

| Sprint | Dates | Goal | Main items |
|---|---|---|---|
| 1 (done) | before 23 Nov | Sensor readings reach a phone over BLE on USB power | PB-09, PB-10, PB-11 |
| **2** | Mon 23 Nov – Sun 29 Nov | Harvesting chain working ✅ (23 Nov); **unoptimized evidence complete** (D1–D4, unoptimized column) | PB-27–PB-31c ✅, PB-48, PB-02–PB-08, PB-12–PB-16, PB-42–PB-44. Stretch: PB-17 |
| **3** | Mon 30 Nov – Sun 6 Dec | **STM32 optimized**: STOP2 + RTC, GPIO analog, no active waits, measured | PB-17–PB-21, PB-24, PB-25 (MCU part) |
| **4** | Mon 7 Dec – Sun 13 Dec | **BLE optimized and frozen**: burst beacon, all optimized evidence committed | PB-22, PB-23, PB-25, PB-26, PB-45–PB-47. Report outline agreed |
| **5** | Mon 14 Dec – Sun 20 Dec | Hardware buffer; optimized node on the harvesting chain; **full report draft** | PB-49, PB-38, PB-39 draft |
| **6** | Mon 21 Dec – Mon 4 Jan | **Report submitted** | PB-37, PB-39 final by Wed 30 Dec, PB-40. 31 Dec – 4 Jan is buffer |

Being ahead on the harvesting chain gives Sprint 5 as slack. If anything slips, protect the report items: both code versions, PPK2 screenshots and nRF Connect screenshots.

### Working agreements

- One branch per backlog item, named `<area>/<id>-<short-name>`, e.g. `firmware/pb-08-printf-debug`, `ble/pb-22-burst-beacon`.
- Pull requests into `main`, one reviewer, link the backlog ID in the PR title.
- After changing the pinout in CubeMX, regenerate and keep custom code inside the `USER CODE` blocks.
- Commit sketches, source, `.ioc`, measurement exports (`.csv`, `.ppk`), screenshots and photos. Do not commit build output.

---

## 5. Repository layout

| Path | What it is |
|---|---|
| `AmbientIoT.pdf` | Course user guide (wiring, CubeMX, framing, SB14/SB9, PMU at 3.3 V, profiling, optimizations) |
| `AmbientIoT_STM32/` | **STM32CubeIDE project** for the Nucleo L412KB (`AmbientIoT.ioc`, `Core/Src/main.c`, `Core/Src/sht3x.c`). Unoptimized on `main` and tag `v1-unoptimized`; on each `optimization/*` branch, the code of that step |
| `AmbientIoT_BLE/` | **Our XIAO sketch for the optimized steps** (burst beacon from step 4, wake-up interrupt, −4 dBm, DC-DC and LEDs off from step 5). Only on the `optimization/4-…` to `6-…` branches |
| `AmbientIoT_STM32_optimized/` | **Optimized STM32 project** (RTC + STOP2), from the course `IoT_test`, unchanged so far. Import the `STM32CubeIDE/` subfolder; see its [README](AmbientIoT_STM32_optimized/README.md) |
| `unoptimized_BLE_full_connection/` | XIAO nRF52840 sketch for the connected BLE UART baseline |
| `optimized_BLE_burst_beaconing/` | **Optimized XIAO sketch** (burst beacon), from the course, unchanged so far; see its [README](optimized_BLE_burst_beaconing/README.md) |
| `docs/` | `wiring.svg` (signals), `power-wiring.svg` (harvesting chain), `power-and-solder-bridges.svg`; `photos/` (setup photos and sketches) and `nrf-connect/` (app screenshots), files named `YYYY-MM-DD_<what>` |
| `measurements/` | PPK2 runs, one folder per run (`YYYY-MM-DD_<what>/`) with screenshots, gzipped CSV exports and a `README.md` note on conditions and results. Raw `.csv` files are git-ignored; commit the `.csv.gz` |
| `wetransfer_ambient-iot-source-code_2026-09-11_0745/` | Course-provided reference code, reviewed 24 Nov. Not committed: the parts we use are copied into the two optimized folders |

---

## 6. Milestones

| # | Milestone | Target date | Gate |
|---|---|---|---|
| M0 | Team organised, deadline known | Mon 23 Nov 2026 | PB-01 ✅, PB-02 to PB-04 |
| M1 | Data on phone (USB power) | ✅ reached (date to record) | Step 2 gate |
| M2 | Runs from supercap + PMU + solar | ✅ 23–24 Nov 2026 | Step 3 gate |
| M3 | Unoptimized evidence complete, `v1-unoptimized` tagged | ✅ 8–21 Dec 2026 | Step 4 gate |
| M4 | STM32 optimization measured | ✅ 21–30 Dec 2026 | Step 5 gate |
| M5 | Optimized evidence complete, `v2-optimized` tagged | ✅ 30 Dec 2026 | Step 6 gate |
| M6 | Report draft complete | Sun 20 Dec 2026 | PB-39 draft |
| M7 | Report final | Wed 30 Dec 2026 | PB-39 |
| M8 | **Report submitted** | **Mon 4 Jan 2027** | Course deadline |

---

## 7. Risks and open questions

| Risk / question | Mitigation |
|---|---|
| Lab access limited over the Christmas break | Finish all hardware work and evidence by Sun 20 Dec; check access early (PB-03) |
| Harvesting setup taken apart before it is photographed with the load | Photograph it with the Nucleo connected before reusing the parts for PPK2 profiling (PB-48) |
| Report evidence collected from the wrong code | Tag each version first, then take every screenshot and photo from the tagged build; note the commit with each file |
| Which SHT sensor do we actually have (K1)? Silent zero readings would invalidate the nRF Connect screenshots | Check the part marking and the read result before any screenshot (PB-06, PB-07) |
| SB14/SB9 joints are delicate (already redone once) | Strain-relieve the wires; if the board misbehaves, check these joints first |
| USB connected at the same time as an external supply | Unplug the USB cable and remove the SB14/SB9 jumpers before every external, harvesting or PPK2 run |
| Losing SWD access after setting GPIOA to analog (K11) | Write the recovery procedure first (PB-20) |
| Course optimized code has hidden problems | Import unchanged, measure, then change one thing at a time with a PPK2 run after each (PB-25, PB-50, PB-51) |
| Desoldering the SHT LED damages the breakout | Let the most experienced solderer do it once, photograph the result |
| Supercap over-voltage (above 4.1 V) damages the PMU | Always measure with a multimeter before connecting to VBAT |
| Beacon not caught by the phone in the 2 s window | Test with several phones, tune interval and window (PB-26) |
