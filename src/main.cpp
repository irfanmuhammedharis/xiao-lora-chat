// LoRa point-to-point chat / ping demo for the Seeed XIAO nRF52840 + Wio-SX1262 kit.
//
// Flash the SAME firmware on two kits. Each node:
//   - sends a numbered PING every 5 seconds
//   - prints everything it receives (with RSSI/SNR) to the serial monitor
//   - sends anything you type in the serial monitor as a chat message
//
// Open the serial monitor at 115200 baud on both devices to watch them talk.

#include <Arduino.h>
#include <RadioLib.h>

// ---------------------------------------------------------------------------
// Radio settings — MUST match on both devices.
// Set the frequency legal for your region: 865.0 (India IN865),
// 868.0 (EU868), 915.0 (US915), 923.0 (AS923), ...
// The Wio-SX1262 kit antenna is rated 862-930 MHz.
// ---------------------------------------------------------------------------
static const float    FREQ_MHZ       = 865.0;
static const float    BANDWIDTH_KHZ  = 125.0;
static const uint8_t  SPREADING     = 9;      // SF9: good range/speed balance
static const uint8_t  CODING_RATE   = 7;      // 4/7
static const uint8_t  SYNC_WORD     = 0x2B;   // private network sync word
static const int8_t   TX_POWER_DBM  = 22;     // SX1262 max
static const uint32_t PING_INTERVAL_MS = 5000;

// Wio-SX1262 wiring on this kit (from variant.h): CS=D4, DIO1=D1, RESET=D2, BUSY=D3
SX1262 radio = new Module(SX126X_CS, SX126X_DIO1, SX126X_RESET, SX126X_BUSY);

volatile bool packetFlag = false;
static char nodeId[5];
static uint32_t pingCounter = 0;
static uint32_t lastPingMs = 0;
static bool transmitting = false;

void onDio1(void)
{
    packetFlag = true;
}

static void startListening(void)
{
    int state = radio.startReceive();
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print("[radio] startReceive failed, code ");
        Serial.println(state);
    }
}

static void sendMessage(const String &text)
{
    transmitting = true;
    Serial.print("[TX] ");
    Serial.println(text);

    int state = radio.transmit(text.c_str());   // blocking; DIO1 fires on completion
    if (state == RADIOLIB_ERR_NONE) {
        Serial.println("[TX] sent OK");
    } else {
        Serial.print("[TX] failed, code ");
        Serial.println(state);
    }

    packetFlag = false;                 // discard the TX-done interrupt
    transmitting = false;
    startListening();
}

void setup()
{
    Serial.begin(115200);
    // wait up to 10 s for the serial monitor so no boot output is missed
    for (int i = 0; i < 100 && !Serial; i++)
        delay(100);

    // short id derived from the chip's factory-programmed device address
    snprintf(nodeId, sizeof(nodeId), "%04x", (uint16_t)(NRF_FICR->DEVICEADDR[0] & 0xFFFF));

    Serial.println();
    Serial.println("=====================================");
    Serial.println(" XIAO nRF52840 + Wio-SX1262 LoRa chat");
    Serial.print  (" Node ID : ");  Serial.println(nodeId);
    Serial.print  (" Freq    : ");  Serial.print(FREQ_MHZ); Serial.println(" MHz");
    Serial.println(" Type a message + Enter to send it.");
    Serial.println("=====================================");

    // TCXO on DIO3 at 1.8 V (kit design), 8-symbol preamble
    int state = radio.begin(FREQ_MHZ, BANDWIDTH_KHZ, SPREADING, CODING_RATE,
                            SYNC_WORD, TX_POWER_DBM, 8, 1.8, false);
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print("[radio] SX1262 init FAILED, code ");
        Serial.println(state);
        while (true) {
            digitalToggle(LED_RED);
            delay(200);
        }
    }

    // RF switch: DIO2 drives TX enable, RXEN pin drives the RX side
    radio.setDio2AsRfSwitch(true);
    radio.setRfSwitchPins(SX126X_RXEN, RADIOLIB_NC);
    radio.setCurrentLimit(140);

    radio.setDio1Action(onDio1);
    startListening();

    Serial.println("[radio] SX1262 init OK, listening...");
}

void loop()
{
    // ---- incoming packet ----
    if (packetFlag && !transmitting) {
        packetFlag = false;

        String text;
        int state = radio.readData(text);
        if (state == RADIOLIB_ERR_NONE && text.length() > 0) {
            digitalToggle(LED_BLUE);
            Serial.print("[RX] ");
            Serial.print(text);
            Serial.print("   (RSSI ");
            Serial.print(radio.getRSSI());
            Serial.print(" dBm, SNR ");
            Serial.print(radio.getSNR());
            Serial.println(" dB)");
        } else if (state != RADIOLIB_ERR_NONE) {
            Serial.print("[RX] read failed, code ");
            Serial.println(state);
        }
        startListening();
    }

    // ---- periodic ping ----
    if (millis() - lastPingMs >= PING_INTERVAL_MS) {
        lastPingMs = millis();
        digitalToggle(LED_GREEN);
        sendMessage(String("PING #") + (++pingCounter) + " from " + nodeId);
    }

    // ---- chat from the serial monitor ----
    if (Serial.available()) {
        String line = Serial.readStringUntil('\n');
        line.trim();
        if (line.length() > 0)
            sendMessage(String(nodeId) + ": " + line);
    }
}
