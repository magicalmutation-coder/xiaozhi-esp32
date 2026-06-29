#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// I2S Speaker (NS4168 digital amplifier)
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_42  // NS4168_BCLK
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_41  // NS4168_LRCLK
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_1   // NS4168_SDATA

// I2S Microphone (MEMS digital mic)
#define AUDIO_I2S_MIC_GPIO_SCK  GPIO_NUM_3   // MIC_SCK
#define AUDIO_I2S_MIC_GPIO_WS   GPIO_NUM_14  // MIC_WS
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_46  // MIC_SD

// Display (ST7796 480x320 via SPI)
#define DISPLAY_SPI_HOST        SPI3_HOST
#define DISPLAY_SPI_SCLK_HZ     (80 * 1000 * 1000)
#define DISPLAY_MOSI_PIN        GPIO_NUM_21  // LCD_SDA
#define DISPLAY_CLK_PIN         GPIO_NUM_47  // LCD_SCK
#define DISPLAY_DC_PIN          GPIO_NUM_45  // LCD_D/C
#define DISPLAY_RST_PIN         GPIO_NUM_20  // LCD_RST
#define DISPLAY_CS_PIN          GPIO_NUM_NC  // CS tied to GND on PCB
#define DISPLAY_BACKLIGHT_PIN   GPIO_NUM_2
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

#define LCD_TYPE_ST7796_SERIAL
#define DISPLAY_WIDTH           480
#define DISPLAY_HEIGHT          320
#define DISPLAY_MIRROR_X        false
#define DISPLAY_MIRROR_Y        false
#define DISPLAY_SWAP_XY         true
#define DISPLAY_INVERT_COLOR    true
#define DISPLAY_RGB_ORDER       LCD_RGB_ELEMENT_ORDER_BGR
#define DISPLAY_OFFSET_X        0
#define DISPLAY_OFFSET_Y        0
#define DISPLAY_SPI_MODE        0

// Buttons
#define BOOT_BUTTON_GPIO        GPIO_NUM_19  // 5-way nav switch center press

// LED
#define BUILTIN_LED_GPIO        GPIO_NUM_48  // WS2812 RGB LED

#endif // _BOARD_CONFIG_H_
