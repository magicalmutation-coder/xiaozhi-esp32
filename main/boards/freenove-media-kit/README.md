# Freenove Media Kit (FNK0102) for ESP32-S3

A voice-interactive AI assistant board with 3.5" display, speaker, microphone, and camera.

## Hardware

| Component | Spec |
|-----------|------|
| SoC | ESP32-S3, 16MB flash, 8MB PSRAM |
| Display | 3.5" TFT, 320x480, **ST7796**, SPI |
| Speaker | NS4168 I2S digital amplifier (2x 4Ω 3W) |
| Microphone | Dual MEMS I2S digital mics |
| LED | WS2812 RGB (GPIO48) |
| Buttons | 5-way navigation switch (center=GPIO19) |
| Camera | OV2640 (optional, on FPC connector) |
| SD Card | microSD on SPI (GPIO38/39/40) |

## Pin Mapping

| Function | GPIO |
|----------|------|
| LCD MOSI | 21 |
| LCD SCK | 47 |
| LCD DC | 45 |
| LCD RST | 20 |
| LCD CS | GND (always selected) |
| Speaker BCLK | 42 |
| Speaker LRC | 41 |
| Speaker DIN | 1 |
| Mic SCK | 3 |
| Mic WS | 14 |
| Mic DIN | 46 |
| Button | 19 |
| LED | 48 |
| SD CMD | 38 |
| SD CLK | 39 |
| SD D0 | 40 |

## Building

```bash
cd xiaozhi-esp32
docker run -it --rm -v ${PWD}:/project -w /project espressif/idf:v5.5.2
idf.py set-target esp32s3
idf.py menuconfig
```

In menuconfig: **Xiaozhi ESP32 Config → Board type** → `Freenove Media Kit (FNK0102)`

```bash
idf.py build
```

## Flashing

Connect via USB-C. Windows usually detects as `COM4` or similar (CH9102 UART).

```bash
idf.py -p COM4 flash monitor
```

## Notes

- The LCD backlight is always on when powered (no software control).
- The 5-way navigation switch has only the center press mapped. Directional inputs (up/down/left/right) use an analog resistor ladder on ADC and are not supported by this firmware.
- The OV2640 camera is detected but not used for AI vision queries in the default build.
