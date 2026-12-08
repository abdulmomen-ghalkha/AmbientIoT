# Optimized XIAO nRF52840 firmware (course reference, unchanged)

This is the course-provided `optimized_BLE_burst_beaconing` sketch (course WeTransfer, 11 Sep 2026), copied **without code changes**. The original file had no extension; it is saved here as `optimized_BLE_burst_beaconing.ino` in a folder of the same name so the Arduino IDE can open it. Our fixes come in later, separate commits.

## What the sketch does

| | |
|---|---|
| Start-up | Turns the RGB LED off, enables the DC-DC converter, starts Bluefruit, TX power **−4 dBm**, name **EcoNode** |
| Idle | Attaches a falling-edge interrupt to the UART RX pin and calls `suspendLoop()` (sleeps) |
| On wake-up | The STM32's `0xFF` wake byte triggers the interrupt; the sketch starts `Serial1` at 115200 baud and reads `STX` … `ETX` |
| Advertising | Parses `T,H,ADC`, puts 8 bytes of manufacturer data in a **non-connectable** advertisement, advertises for **2 s** at a 100 ms interval, then stops and sleeps again |

Manufacturer data, little-endian:

| Bytes | Content |
|---|---|
| 0–1 | `FF FF` (test company ID) |
| 2–3 | temperature × 100, signed 16-bit |
| 4–5 | relative humidity × 100, unsigned 16-bit |
| 6–7 | raw soil-moisture ADC value, unsigned 16-bit |

Example: `FF FF 2E 09 A8 11 00 00` decodes to 0x092E = 2350 → 23.50 °C, 0x11A8 = 4520 → 45.20 %RH, ADC 0.

## Seeing the data in nRF Connect

There is no connection any more. Open the **Scanner** tab and look for **EcoNode**. It only appears during the 2 s burst after each STM32 wake-up (about every 31 s). Tap it to see the manufacturer data as hex, take the screenshot during a burst, and decode the bytes in the report as above.

## Known issue (to fix later)

`sd_power_dcdc_mode_set(NRF_POWER_DCDC_ENABLE)` is called **before** `Bluefruit.begin()`. That function belongs to the Bluetooth stack (SoftDevice), which only starts inside `begin()`, so the call most likely fails and the DC-DC converter stays off. Plan: move it after `begin()` and compare the PPK2 radio peaks before and after.
