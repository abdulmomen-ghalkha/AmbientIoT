// Optimization step 4 (guide XII.4): connectionless burst beacon.
//
// Derived from the step 5 sketch (interrupt_test_optimized.ino) so that the
// two differ ONLY in the step 5 (XII.5) items:
//
//   step 4 (this file)                     step 5
//   Serial1 always on, polled in loop()    UART off, sleep until 0xFF wake byte
//   TX power +4 dBm (unoptimized value)    -4 dBm
//   DC-DC off                              DC-DC on (after Bluefruit.begin())
//   only the blue status LED off           red, green and blue LEDs off
//
// Everything else is identical: name, parsing, packet, 2 s burst.
// The STM32 sends STX "T,H,ADC" ETX every 30 s, without a 0xFF wake byte.
//
// The blue status LED is switched off here too: the Seeed variant declares
// the active-low LEDs as active-high, so the library would leave it lit
// after every burst (~0.39 mA) and distort the step 4 result.

#include <bluefruit.h>

#define DEBUG 0        // 1 = print messages, 0 = no Serial (for measuring)

#if DEBUG
  #define LOG(x) Serial.println(x)
#else
  #define LOG(x)
#endif

// company ID, temperature, humidity, soil ADC (2 bytes each)
uint8_t mfg_data[8] = {0xFF, 0xFF, 0, 0, 0, 0, 0, 0};

// Reads one message. Returns true only if STX and ETX both arrived.
bool readMessage(char *buf, size_t size) {
    size_t n = 0;
    bool started = false;
    unsigned long startTime = millis();

    while (millis() - startTime < 200) {
        if (Serial1.available() > 0) {
            char c = Serial1.read();

            if (c == 0x02) {                  // STX: start a new message
                n = 0;
                started = true;
            }
            else if (started && c == 0x03) {  // ETX: message complete
                buf[n] = '\0';
                return true;
            }
            else if (started && n < size - 1) {
                buf[n++] = c;
            }
        }
    }
    return false;
}

void updatePacket() {
    Bluefruit.Advertising.clearData();
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addData(BLE_GAP_AD_TYPE_MANUFACTURER_SPECIFIC_DATA, mfg_data, sizeof(mfg_data));
    Bluefruit.Advertising.addName();
}

void setup() {
#if DEBUG
    Serial.begin(115200);
#endif

    // Step 4: UART always on, as in the unoptimized sketch (step 5: off between frames)
    Serial1.begin(115200);

    // Only the blue status LED off (see header); red/green are step 5
    pinMode(LED_BLUE, OUTPUT);
    digitalWrite(LED_BLUE, HIGH);            // HIGH = off on this board

    Bluefruit.autoConnLed(false);
    Bluefruit.begin();
    // Step 4: no DC-DC (step 5 enables it here, after begin())
    Bluefruit.setTxPower(4);                 // step 4: +4 dBm as unoptimized (step 5: -4)
    Bluefruit.setName("EcoNode");
    Bluefruit.Advertising.setType(BLE_GAP_ADV_TYPE_NONCONNECTABLE_NONSCANNABLE_UNDIRECTED);
    Bluefruit.Advertising.setInterval(160, 160);
}

void loop() {
    // 1. Wait for data by polling the UART (step 5 replaces this with
    //    sleeping until the STM32's 0xFF wake byte)
    if (Serial1.available() == 0) {
        return;
    }

    // 2. Read the message
    char message[32];
    bool complete = readMessage(message, sizeof(message));

    if (!complete) {
        LOG("No complete message");
        return;                               // keep polling
    }
    LOG(message);

    // 3. Split "23.50,45,1234" into three numbers
    char *part = strtok(message, ",");
    if (part == NULL) return;
    float temperature = atof(part);

    part = strtok(NULL, ",");
    if (part == NULL) return;
    float humidity = atof(part);

    part = strtok(NULL, ",");
    if (part == NULL) return;
    int soil = atoi(part);

    // 4. Pack them into bytes, low byte first
    int16_t  t = lroundf(temperature * 100);
    uint16_t h = lroundf(humidity * 100);
    uint16_t s = soil;
    memcpy(&mfg_data[2], &t, 2);
    memcpy(&mfg_data[4], &h, 2);
    memcpy(&mfg_data[6], &s, 2);

    // 5. Broadcast for 2 seconds
    updatePacket();
    Bluefruit.Advertising.start(0);
    delay(2000);
    Bluefruit.Advertising.stop();
}
