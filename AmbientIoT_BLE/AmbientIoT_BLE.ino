// AmbientIoT XIAO nRF52840 firmware, optimized step by step (guide section XII).
//
// Step 4 (XII.4): connectionless burst beaconing instead of a connected
// BLE UART link. The STM32 sends one frame every 30 s:
//     STX "T,H,ADC" ETX      e.g. "\x02" "23.92,26,0" "\x03"
// The XIAO packs the values into Manufacturer Specific Data, advertises
// non-connectable every 100 ms for 2 s, and then the radio is off until the
// next frame. A phone reads the data with a scanner, without connecting.
//
// Deliberately NOT changed yet (step 5, XII.5), so each step is measured on
// its own: Serial1 stays open and is polled (no 0xFF wake-up interrupt),
// TX power +4 dBm as in the unoptimized sketch, DC-DC off, LEDs at defaults.
//
// Manufacturer data, little-endian (same contract as the course sketch):
//   bytes 0-1  0xFFFF  company ID reserved for testing
//   bytes 2-3  int16   temperature x 100   (2392 = 23.92 C)
//   bytes 4-5  uint16  humidity x 100      (2600 = 26.00 %RH)
//   bytes 6-7  uint16  soil moisture, raw 12-bit ADC value

#include <bluefruit.h>

static const uint8_t  BURST_S          = 2;    // advertise for 2 s per frame
static const uint16_t ADV_INTERVAL_625 = 160;  // 160 x 0.625 ms = 100 ms

char    rx_buffer[32];
uint8_t rx_index  = 0;
bool    receiving = false;

uint8_t mfg_data[8] = {0xFF, 0xFF, 0, 0, 0, 0, 0, 0};

// Parse "T,H,ADC" into mfg_data. Returns false if the frame is malformed.
static bool parse_frame(char *s)
{
  char *t_str = strtok(s, ",");
  char *h_str = strtok(NULL, ",");
  char *a_str = strtok(NULL, ",");
  if (t_str == NULL || h_str == NULL || a_str == NULL) return false;

  int16_t  t = (int16_t)lroundf(atof(t_str) * 100.0f);
  uint16_t h = (uint16_t)lroundf(atof(h_str) * 100.0f);
  uint16_t a = (uint16_t)atoi(a_str);

  mfg_data[2] = t & 0xFF;  mfg_data[3] = (t >> 8) & 0xFF;
  mfg_data[4] = h & 0xFF;  mfg_data[5] = (h >> 8) & 0xFF;
  mfg_data[6] = a & 0xFF;  mfg_data[7] = (a >> 8) & 0xFF;
  return true;
}

// Put the new data in the advertising packet and advertise for BURST_S.
// Bluefruit stops advertising by itself when the timeout expires (fast-phase
// timeout set to the same value in setup()), which switches the radio off
// until the next frame.
static void start_burst(void)
{
  Bluefruit.Advertising.stop();
  Bluefruit.Advertising.clearData();
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addData(BLE_GAP_AD_TYPE_MANUFACTURER_SPECIFIC_DATA,
                                mfg_data, sizeof(mfg_data));
  Bluefruit.Advertising.addName();   // "IoT_Node", so the scanner shows a name
  Bluefruit.Advertising.start(BURST_S);
}

void setup()
{
  Serial.begin(115200);    // USB debug output (only seen when USB is connected)
  Serial1.begin(115200);   // UART from the STM32

  // The library's blue "connection LED" must not run here. The XIAO's LEDs
  // are active-low, but the Seeed variant declares LED_STATE_ON = 1, so
  // after each burst the library "switches it off" by driving it LOW, which
  // lights it until the next burst (~0.3-0.4 mA). In the unoptimized sketch
  // the same inversion kept it dark while connected, so disabling it keeps
  // the steps comparable. The other LEDs are handled in step 5.
  Bluefruit.autoConnLed(false);
  pinMode(LED_BLUE, OUTPUT);
  digitalWrite(LED_BLUE, HIGH);   // HIGH = off on the XIAO

  Bluefruit.begin();
  Bluefruit.setTxPower(4); // unchanged from the unoptimized sketch (step 5: -4 dBm)
  Bluefruit.setName("IoT_Node");

  // Broadcast only: nobody can connect, no scan response.
  Bluefruit.Advertising.setType(BLE_GAP_ADV_TYPE_NONCONNECTABLE_NONSCANNABLE_UNDIRECTED);
  Bluefruit.Advertising.setInterval(ADV_INTERVAL_625, ADV_INTERVAL_625);
  // Bluefruit advertises in a "fast" phase first, whose own timeout defaults
  // to 30 s, and only applies start(timeout) after it. Without this line a
  // 2 s burst lasts 30 s, i.e. the beacon never stops with a 30 s cycle.
  Bluefruit.Advertising.setFastTimeout(BURST_S);
  Bluefruit.Advertising.restartOnDisconnect(false);
  // No advertising until the first frame arrives.
}

void loop()
{
  while (Serial1.available())
  {
    char c = (char)Serial1.read();

    if (c == 0x02)                       // STX: start of a frame
    {
      rx_index  = 0;
      receiving = true;
    }
    else if (c == 0x03)                  // ETX: frame complete
    {
      if (receiving)
      {
        rx_buffer[rx_index] = '\0';
        Serial.print("Frame: ");
        Serial.println(rx_buffer);
        if (parse_frame(rx_buffer)) start_burst();
      }
      receiving = false;
    }
    else if (receiving)
    {
      if (rx_index < sizeof(rx_buffer) - 1) rx_buffer[rx_index++] = c;
      else receiving = false;            // too long: drop the frame
    }
  }
}
