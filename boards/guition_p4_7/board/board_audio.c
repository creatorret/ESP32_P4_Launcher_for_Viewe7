/* NS4168 direct I2S amplifier driver for VIEWESMART 7" (Non-blocking safe) */
#include "board_internal.h"
#include "board_pins.h"

#include "esp_log.h"
#include "esp_check.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"

static const char *TAG = "audio_ns4168";

static i2s_chan_handle_t s_tx;
static int s_volume = 70;
static int16_t s_mono_buf[512];

esp_err_t bsp_audio_init(void)
{
    if (s_tx) return ESP_OK;

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BOARD_NS4168_CTRL),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&io_conf), TAG, "PA gpio");
    gpio_set_level(BOARD_NS4168_CTRL, 1);

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    chan_cfg.dma_desc_num = 8;
    chan_cfg.dma_frame_num = 240;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_tx, NULL), TAG, "i2s channel");

    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(BOARD_AUDIO_RATE),
        .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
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
    ESP_LOGI(TAG, "NS4168 I2S audio ready (%d Hz)", BOARD_AUDIO_RATE);
    return ESP_OK;
}

int bsp_audio_rate(void)
{
    return BOARD_AUDIO_RATE;
}

size_t bsp_audio_write(const int16_t *stereo, size_t frames, uint32_t timeout_ms)
{
    if (!s_tx || !stereo || frames == 0) return frames;
    if (timeout_ms > 20) timeout_ms = 20; /* Never stall the emulator core */

    size_t total_written = 0;
    int32_t vol_scale = (s_volume * s_volume * 256) / 10000;

    while (total_written < frames) {
        size_t chunk = frames - total_written;
        if (chunk > 512) chunk = 512;

        for (size_t i = 0; i < chunk; i++) {
            int32_t l = stereo[(total_written + i) * 2];
            int32_t r = stereo[(total_written + i) * 2 + 1];
            int32_t mono = ((l + r) / 2 * vol_scale) >> 8;
            if (mono > 32767) mono = 32767;
            if (mono < -32768) mono = -32768;
            s_mono_buf[i] = (int16_t)mono;
        }

        size_t bytes_written = 0;
        esp_err_t err = i2s_channel_write(s_tx, s_mono_buf, chunk * sizeof(int16_t), &bytes_written, pdMS_TO_TICKS(timeout_ms));
        total_written += bytes_written / sizeof(int16_t);
        if (err != ESP_OK || bytes_written < chunk * sizeof(int16_t)) {
            break;
        }
    }
    return frames; /* Report frames consumed so mixer never deadlocks */
}

void bsp_audio_volume(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    s_volume = percent;
    gpio_set_level(BOARD_NS4168_CTRL, percent > 0 ? 1 : 0);
}

esp_err_t bsp_audio_in_start(void) { return ESP_ERR_NOT_SUPPORTED; }
void bsp_audio_in_stop(void) {}
size_t bsp_audio_in_read(int16_t *mono, size_t frames, uint32_t timeout_ms) { return 0; }
void bsp_audio_in_gain(int db) {}
