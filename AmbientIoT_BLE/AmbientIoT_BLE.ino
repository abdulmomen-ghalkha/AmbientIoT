#include <bluefruit.h>

#define DEBUG 0        // 1 = print messages, 0 = no Serial (for measuring)

#if DEBUG
  #define LOG(x) Serial.println(x)
#else
  #define LOG(x)
#endif

#define WAKE_PIN PIN_SERIAL1_RX

// company ID, temperature, humidity, soil ADC (2 bytes each)
uint8_t mfg_data[8] = {0xFF, 0xFF, 0, 0, 0, 0, 0, 0};

bool dcdcOn = false;

void wake_isr() {
    resumeLoop();
}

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

    // All LEDs off (HIGH = off on this board)
    pinMode(LED_RED, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_BLUE, OUTPUT);
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_BLUE, HIGH);

    Bluefruit.autoConnLed(false);
    Bluefruit.begin();
    dcdcOn = (sd_power_dcdc_mode_set(NRF_POWER_DCDC_ENABLE) == NRF_SUCCESS);
    Bluefruit.setTxPower(-4);
    Bluefruit.setName("EcoNode");
    Bluefruit.Advertising.setType(BLE_GAP_ADV_TYPE_NONCONNECTABLE_NONSCANNABLE_UNDIRECTED);
    Bluefruit.Advertising.setInterval(160, 160);
}

void loop() {
    // 1. Sleep until the STM32 sends the wake byte
    pinMode(WAKE_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(WAKE_PIN), wake_isr, FALLING);
    suspendLoop();
    detachInterrupt(digitalPinToInterrupt(WAKE_PIN));

    // 2. Read the message
    char message[32];
    Serial1.begin(115200);
    bool complete = readMessage(message, sizeof(message));
    Serial1.end();

    if (!complete) {
        LOG("No complete message");
        return;                               // back to sleep
    }
    LOG(message);
    LOG(dcdcOn ? "DC-DC on" : "DC-DC failed");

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