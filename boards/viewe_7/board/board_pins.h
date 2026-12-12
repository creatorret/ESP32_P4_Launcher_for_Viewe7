/* VIEWESMART 7" 1024x600 (ESP32-P4-S070-WBA: JD9165 MIPI-DSI, GT911, NS4168) pin map. */
#pragma once

#define BOARD_LCD_H_RES         1024
#define BOARD_LCD_V_RES         600
#define BOARD_LCD_BL_GPIO       23      /* PWM */
#define BOARD_LCD_RST_GPIO      22
#define BOARD_LCD_PWR_1V8_GPIO  4
#define BOARD_LCD_PWR_3V3_GPIO  5
#define BOARD_DSI_PHY_LDO_CHAN  3
#define BOARD_DSI_PHY_LDO_MV    2500

#define BOARD_TP_I2C_SDA        7
#define BOARD_TP_I2C_SCL        8

/* NS4168 I2S digital audio amplifier (no I2C codec) */
#define BOARD_I2S_MCLK          -1
#define BOARD_I2S_BCLK          33
#define BOARD_I2S_WS            32
#define BOARD_I2S_DOUT          34
#define BOARD_AUDIO_PA_CTRL     31      /* High = Left/Right stereo mode on NS4168 */

#define BOARD_SD_CLK            43
#define BOARD_SD_CMD            44
#define BOARD_SD_D0             39
#define BOARD_SD_D1             40
#define BOARD_SD_D2             41
#define BOARD_SD_D3             42
#define BOARD_SD_LDO_CHAN       4

#define BOARD_I2C_PORT          1       /* GT911 */
#define BOARD_AUDIO_RATE        48000
