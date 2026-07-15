# LoRa Chat — XIAO nRF52840 + Wio-SX1262

Point-to-point LoRa communication between two [Seeed XIAO nRF52840 & Wio-SX1262 kits](https://wiki.seeedstudio.com/xiao_nrf52840&_wio_SX1262_kit_for_meshtastic/), with everything shown in the serial monitor. No Meshtastic — a minimal [RadioLib](https://github.com/jgromes/RadioLib) program.

Flash the **same firmware on both kits**. Each node:

- sends `PING #n from <id>` every 5 seconds
- prints every received packet with **RSSI / SNR**
- transmits anything you type in the serial monitor (two-way chat)
- LEDs: green blink = TX, blue blink = RX

## Configure

Edit the top of [`src/main.cpp`](src/main.cpp):

- `FREQ_MHZ` — **must be legal for your region** and identical on both devices: `865.0` (India IN865, default), `868.0` (EU868), `915.0` (US915)
- spreading factor / bandwidth / sync word if you want

## Build & flash

```sh
pio run                                   # build
```

**Flash via serial DFU** (board running any app): open its port at 1200 baud and close it (drops into DFU), then:

```sh
adafruit-nrfutil dfu serial -p /dev/ttyACM0 -b 115200 --singlebank \
    -pkg .pio/build/xiao_lora_chat/firmware.zip
```

Or double-tap the reset button and copy a UF2 onto the `XIAO-SENSE` drive.

> Requires the updated UF2 bootloader (0.11.0, SoftDevice S140 v7). Factory boards ship with 0.6.1 which must be updated first — see
> [Adafruit_nRF52_Bootloader releases](https://github.com/adafruit/Adafruit_nRF52_Bootloader/releases) (`update-xiao_nrf52840_ble_sense_bootloader-*_nosd.uf2`).

## Watch it work

Open the serial monitor on both devices at **115200 baud** (`pio device monitor`). You'll see each node's pings arrive on the other, with signal stats. Type a line + Enter to send a chat message.

## Project layout

- `src/main.cpp` — the whole program
- `variants/seeed_xiao_nrf52840_kit/` — board variant (pin map, SX1262 wiring) from the Meshtastic project
- `boards/xiao_ble_sense.json`, `nrf52840_s140_v7.ld` — board definition and SoftDevice-v7 linker script matching the 0.11.0 bootloader
