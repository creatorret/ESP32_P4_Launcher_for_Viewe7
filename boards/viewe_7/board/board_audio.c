/*
 * NS4168 I2S amplifier on I2S0 (GPIO 31 enable, BCLK=33, WS=32, DOUT=34).
 * Configured once at BOARD_AUDIO_RATE (16-bit stereo) with software volume scaling.
 */
#include "board_internal.h"
#include "board_pins.h"

#include "esp_log.h"
#include "esp_check.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"

static const char *TAG = "audio";

static i2s_chan_handle_t s_tx;
static int s_volume = 60;
static int16_t s_vol_buf[1024];

esp_err_t bsp_audio_init(void)
{
    if (s_tx) return ESP_OK;

    gpio_config_t ctrl_cfg = {
        .pin_bit_mask = (1ULL << BOARD_AUDIO_PA_CTRL),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&ctrl_cfg);
    gpio_set_level(BOARD_AUDIO_PA_CTRL, 1);

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    chan_cfg.dma_desc_num = 6;
    chan_cfg.dma_frame_num = 480;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_tx, NULL), TAG, "i2s channel");

    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(BOARD_AUDIO_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = BOARD_I2S_BCLK,
            .ws   = BOARD_I2S_WS,
            .dout = BOARD_I2S_DOUT,
            .din  = I2S_GPIO_UNUSED,
        },
    };
    esp_err_t err = i2s_channel_init_std_mode(s_tx, &std_cfg);
    if (err == ESP_OK) err = i2s_channel_enable(s_tx);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2S init failed: %s", esp_err_to_name(err));
        i2s_del_channel(s_tx);
        s_tx = NULL;
        return err;
    }

    board_set_cap(BSP_CAP_AUDIO);
    ESP_LOGI(TAG, "NS4168 I2S ready, %d Hz 16-bit stereo", BOARD_AUDIO_RATE);
    return ESP_OK;
}

int bsp_audio_rate(void)
{
    return BOARD_AUDIO_RATE;
}

size_t bsp_audio_write(const int16_t *stereo, size_t frames, uint32_t timeout_ms)
{
    if (!s_tx) return 0;
    size_t total_written = 0;
    int vol = s_volume;

    while (total_written < frames) {
        size_t chunk = frames - total_written;
        if (chunk > 512) chunk = 512;
        size_t samples = chunk * 2;
        for (size_t i = 0; i < samples; i++) {
            s_vol_buf[i] = (int16_t)(((int32_t)stereo[total_written * 2 + i] * vol) / 100);
        }
        size_t written = 0;
        if (i2s_channel_write(s_tx, s_vol_buf, chunk * 4, &written, pdMS_TO_TICKS(timeout_ms)) != ESP_OK) {
            break;
        }
        total_written += written / 4;
        if (written < chunk * 4) break;
    }
    return total_written;
}

void bsp_audio_volume(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    s_volume = percent;
    gpio_set_level(BOARD_AUDIO_PA_CTRL, percent > 0 ? 1 : 0);
}

esp_err_t bsp_audio_in_start(void) { return ESP_ERR_NOT_SUPPORTED; }
void bsp_audio_in_stop(void) {}
size_t bsp_audio_in_read(int16_t *mono, size_t frames, uint32_t timeout_ms) { return 0; }
void bsp_audio_in_gain(int db) {}
