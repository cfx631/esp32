#include "audio_player.h"
#include "wav_decoder.h"
#include "es8311_driver.h"
#include "esp_log.h"
#include "esp_codec_dev.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>

static const char *TAG="audio_play";

#define AUDIO_BUFFER_SIZE (4096)     //4KB缓冲区
#define MAX_FILE_PATH_LEN (256)

typedef struct {
    wav_decoder_t decoder;
    audio_player_state_t state;
    TaskHandle_t task_handle;
    SemaphoreHandle_t mutex;
    audio_player_event_cb_t event_callback;
    audio_player_event_ex_cb_t event_callback_ex;
    void *user_data;
    uint8_t volume;    //音量
    play_mode_t play_mode;
    bool task_running;
    playback_end_reason_t end_reson;
    char current_file[MAX_FILE_PATH_LEN];

    struct{
        bool action;
        uint8_t start_vol;
        uint8_t target_vol;
        uint32_t duration_ms;
        uint32_t start_time;
    }fade;

}audio_player_ctx_t;

static audio_player_ctx_t g_player={0};

static void trigger_event(audio_player_state_t state,playback_end_reason_t reason)
{
    if(g_player.event_callback)
    {
        g_player.event_callback(state,g_player.user_data);
    }
    if(g_player.event_callback_ex)
    {
        audio_player_event_t event={
            .state=state,
            .end_reason=reason,
            .file_path=g_player.current_file,
            .position_ms=audio_player_get_position_ms(),
            .duration_ms = audio_player_get_duration_ms(),
        };
        g_player.event_callback_ex(&event,g_player.user_data);
    }
}

//播放任务
static void audio_player_task(void *arg)
{
    uint8_t *buffer = malloc(AUDIO_BUFFER_SIZE);
    if (!buffer) {
        ESP_LOGE(TAG, "Failed to allocate audio buffer");
        xSemaphoreTake(g_player.mutex,portMAX_DELAY);
        g_player.end_reson=PLAYBACK_END_ERROR;
        xSemaphoreGive(g_player.mutex);
        vTaskDelete(NULL);
        return;
    }

    extern esp_codec_dev_handle_t codec_handle;

    while (g_player.task_running) {
        // 处理淡入淡出音量
        xSemaphoreTake(g_player.mutex, portMAX_DELAY);
        if (g_player.fade.action) {
            uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
            uint32_t elapsed = current_time - g_player.fade.start_time;

            if (elapsed >= g_player.fade.duration_ms) {
                // 淡入淡出完成
                g_player.volume = g_player.fade.target_vol;
                g_player.fade.action = false;
                xSemaphoreGive(g_player.mutex);
                esp_codec_dev_set_out_vol(codec_handle, g_player.volume);
                ESP_LOGI(TAG, "Fade complete: volume=%d", g_player.volume);
            } else {
                // 计算当前音量
                int vol_diff = (int)g_player.fade.target_vol - (int)g_player.fade.start_vol;
                uint8_t current_vol = g_player.fade.start_vol +
                    (vol_diff * elapsed) / g_player.fade.duration_ms;

                if (current_vol != g_player.volume) {
                    g_player.volume = current_vol;
                    xSemaphoreGive(g_player.mutex);
                    esp_codec_dev_set_out_vol(codec_handle, g_player.volume);
                } else {
                    xSemaphoreGive(g_player.mutex);
                }
            }
        } else {
            xSemaphoreGive(g_player.mutex);
        }

        // 暂停状态：等待恢复
        if (g_player.state == AUDIO_PLAYER_STATE_PAUSED) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        // 读取 PCM 数据
        size_t bytes_read = 0;
        xSemaphoreTake(g_player.mutex, portMAX_DELAY);
        esp_err_t ret = wav_decoder_read(&g_player.decoder, buffer, AUDIO_BUFFER_SIZE, &bytes_read);
        xSemaphoreGive(g_player.mutex);

        if (ret != ESP_OK || bytes_read == 0) {
            ESP_LOGI(TAG, "Playback finished");
            xSemaphoreTake(g_player.mutex,portMAX_DELAY);
            play_mode_t mode=g_player.play_mode;
            xSemaphoreGive(g_player.mutex);
            if(mode == PLAY_MODE_LOOP_ONE)  //单曲循环
            {
                ESP_LOGI(TAG,"Loop mode: restarting");
                xSemaphoreTake(g_player.mutex,portMAX_DELAY);
                wav_decoder_seek(&g_player.decoder,0);
                xSemaphoreGive(g_player.mutex);
                continue;
            }
            else
            {
                break;
            }
        }

        // 写入 codec（阻塞调用，无需持有 mutex）
        int write_ret = esp_codec_dev_write(codec_handle, buffer, (int)bytes_read);
        if (write_ret != ESP_CODEC_DEV_OK) {
            ESP_LOGE(TAG, "Codec write failed: %d", write_ret);
            xSemaphoreTake(g_player.mutex,portMAX_DELAY);
            g_player.end_reson=PLAYBACK_END_ERROR;
            xSemaphoreGive(g_player.mutex);
            break;
        }
    }

    free(buffer);

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    wav_decoder_close(&g_player.decoder);
    g_player.state = AUDIO_PLAYER_STATE_IDLE;
    g_player.task_running = false;
//    audio_player_event_cb_t cb = g_player.event_callback;
//    void *user_data = g_player.user_data;
    playback_end_reason_t reason=g_player.end_reson;
    xSemaphoreGive(g_player.mutex);
    trigger_event(AUDIO_PLAYER_STATE_STOPPED,reason);
//    if (cb) {
//        cb(AUDIO_PLAYER_STATE_STOPPED, user_data);
//    }

    vTaskDelete(NULL);
}

esp_err_t audio_player_init(void)
{
    if(g_player.mutex)
    {
        ESP_LOGW(TAG,"Audio player already initialized");
        return ESP_OK;
    }
    memset(&g_player,0,sizeof(audio_player_ctx_t));

    g_player.mutex=xSemaphoreCreateMutex();
    if(!g_player.mutex)
    {
        ESP_LOGE(TAG,"Failed to create mutex");
        return ESP_FAIL;
    }

    g_player.state=AUDIO_PLAYER_STATE_IDLE;
    g_player.volume=80;
    g_player.play_mode=PLAY_MODE_SIGNLE;
    g_player.end_reson=PLAYBACK_END_NORMAL;

    ESP_LOGI(TAG,"Audio player initialized");
    return ESP_OK;
}

/**
   * @brief 播放WAV文件
   *
   * @param file_path 文件路径（如 "/sdcard/music.wav"）
   * @return esp_err_t
   */
esp_err_t audio_player_play(const char *file_path)
{
    if(!g_player.mutex)
    {
        ESP_LOGE(TAG,"Audio player not initialized");
        return ESP_FAIL;
    }
    xSemaphoreTake(g_player.mutex,portMAX_DELAY);

    //停止当前播放
    if(g_player.state!=AUDIO_PLAYER_STATE_IDLE)
    {
        g_player.task_running=false;
        xSemaphoreGive(g_player.mutex);
        vTaskDelay(pdMS_TO_TICKS(200));
        xSemaphoreTake(g_player.mutex,portMAX_DELAY);
        wav_decoder_close(&g_player.decoder);
    }
    //打开新文件
    esp_err_t ret=wav_decoder_open(&g_player.decoder,file_path);
    if(ret != ESP_OK)
    {
        ESP_LOGE(TAG,"Failed to open WAV file");
        xSemaphoreGive(g_player.mutex);
        return ret;
    }

    // 检查采样率是否匹配
    if (g_player.decoder.header.sample_rate != EXAMPLE_SAMPLE_RATE) {
        ESP_LOGW(TAG, "WAV sample rate %lu Hz != configured %d Hz, audio may sound incorrect",
                 g_player.decoder.header.sample_rate, EXAMPLE_SAMPLE_RATE);
    }

    strncpy(g_player.current_file,file_path,MAX_FILE_PATH_LEN);
    g_player.current_file[MAX_FILE_PATH_LEN-1]='\0';

    g_player.state=AUDIO_PLAYER_STATE_PLAYING;
    g_player.task_running=true;
    g_player.end_reson=PLAYBACK_END_NORMAL;

    xTaskCreate(audio_player_task,"audio_player",8192,NULL,5,&g_player.task_handle);

//    if(g_player.event_callback)
//    {
//        g_player.event_callback(AUDIO_PLAYER_STATE_PLAYING,g_player.user_data);
//    }

    xSemaphoreGive(g_player.mutex);

    trigger_event(AUDIO_PLAYER_STATE_PLAYING, PLAYBACK_END_NORMAL);

    ESP_LOGI(TAG,"Started playing :%s",file_path);
    return ESP_OK;
}


  /**
   * @brief 暂停播放
   *
   * @return esp_err_t
   */
esp_err_t audio_player_pause(void)
{
    if(!g_player.mutex)
    {
        return ESP_FAIL;
    }

    xSemaphoreTake(g_player.mutex,portMAX_DELAY);

    if(g_player.state==AUDIO_PLAYER_STATE_PLAYING)
    {
        g_player.state=AUDIO_PLAYER_STATE_PAUSED;
        xSemaphoreGive(g_player.mutex);

        trigger_event(AUDIO_PLAYER_STATE_PAUSED, PLAYBACK_END_NORMAL);
        ESP_LOGI(TAG, "Playback paused");
        return ESP_OK;
    }

    xSemaphoreGive(g_player.mutex);
    return ESP_OK;
}

/**
   * @brief 恢复播放
   *
   * @return esp_err_t
   */
esp_err_t audio_player_resume(void)
{
    if(!g_player.mutex)
    {
        return ESP_FAIL;
    }
    xSemaphoreTake(g_player.mutex,portMAX_DELAY);
    
    if(g_player.state==AUDIO_PLAYER_STATE_PAUSED)
    {
        g_player.state=AUDIO_PLAYER_STATE_PLAYING;
        xSemaphoreGive(g_player.mutex);

        trigger_event(AUDIO_PLAYER_STATE_PLAYING, PLAYBACK_END_NORMAL);
        ESP_LOGI(TAG, "Playback resumed");
        return ESP_OK;
    }

    xSemaphoreGive(g_player.mutex);
    return ESP_OK;
}

 /**
   * @brief 停止播放
   *
   * @return esp_err_t
   */
esp_err_t audio_player_stop(void)
{
    if(!g_player.mutex)
    {
        return ESP_FAIL;
    }
     
    xSemaphoreTake(g_player.mutex, portMAX_DELAY);

    if(g_player.state != AUDIO_PLAYER_STATE_IDLE)
    {
        g_player.state = AUDIO_PLAYER_STATE_STOPPED;
        g_player.task_running=false;
        g_player.end_reson=PLAYBACK_END_USER;
        xSemaphoreGive(g_player.mutex);

        vTaskDelay(pdMS_TO_TICKS(200));
        xSemaphoreTake(g_player.mutex,portMAX_DELAY);
        wav_decoder_close(&g_player.decoder);
        g_player.state=AUDIO_PLAYER_STATE_IDLE;
        memset(g_player.current_file,0,MAX_FILE_PATH_LEN);
        xSemaphoreGive(g_player.mutex);
        ESP_LOGI(TAG,"Playback stopped");
        return ESP_OK;
    }

    xSemaphoreGive(g_player.mutex);
    return ESP_OK;
}

/**
   * @brief 跳转到指定位置
   *
   * @param seconds 秒数
   * @return esp_err_t
   */
esp_err_t audio_player_seek(uint32_t seconds)
{
    if(!g_player.mutex)
    {
        return ESP_FAIL;
    }

    xSemaphoreTake(g_player.mutex,portMAX_DELAY);
    if(g_player.state != AUDIO_PLAYER_STATE_IDLE)
    {
        esp_err_t ret=wav_decoder_seek(&g_player.decoder,seconds);
        xSemaphoreGive(g_player.mutex);
        if(ret == ESP_OK)
        {
            ESP_LOGI(TAG,"Seeked to %lu seconds",seconds);
        }
        return ret;
    }

    xSemaphoreGive(g_player.mutex);
    return ESP_FAIL;
}

/**
   * @brief 按毫秒跳转
   *
   * @param position_ms 目标位置（毫秒）
   * @return esp_err_t
*/
esp_err_t audio_player_seek_ms(uint32_t position_ms)
{
    return audio_player_seek(position_ms/1000);
}

 /**
   * @brief 设置音量（0-100）
   *
   * @param volume 音量值
   * @return esp_err_t
   */
esp_err_t audio_player_set_volume(uint8_t volume)
{
    if(!g_player.mutex)
    {
        return ESP_FAIL;
    }

    if(volume>100)
    {
        volume=100;
    }

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    g_player.volume = volume;
    xSemaphoreGive(g_player.mutex);

    // 设置 ES8311 音量
    extern esp_codec_dev_handle_t codec_handle;
    if (codec_handle) {
        esp_codec_dev_set_out_vol(codec_handle, volume);
    }

    ESP_LOGI(TAG,"Volume set to %d%%",volume);
    return ESP_OK;
}

 /**
   * @brief 获取当前音量
   *
   * @return uint8_t 0-100
   */
uint8_t audio_player_get_volume(void)
{
    return g_player.volume;
}
/**
   * @brief 淡入淡出设置音量（平滑过渡）
   *
   * @param target_volume 目标音量 0-100
   * @param duration_ms 过渡时长（毫秒）
   * @return esp_err_t
   */
esp_err_t audio_player_fade_volume(uint8_t target_volume, uint32_t duration_ms)
{
    if(target_volume>100)
    {
        target_volume=100;
    }
    if(duration_ms==0)
    {
        return audio_player_set_volume(target_volume);
    }
    xSemaphoreTake(g_player.mutex,portMAX_DELAY);
    g_player.fade.action=true;
    g_player.fade.start_vol=g_player.volume;
    g_player.fade.target_vol=target_volume;
    g_player.fade.duration_ms=duration_ms;
    g_player.fade.start_time=xTaskGetTickCount()*portTICK_PERIOD_MS;
    xSemaphoreGive(g_player.mutex);
    ESP_LOGI(TAG, "Fading volume from %d to %d over %lu ms",
               g_player.fade.start_vol, target_volume, duration_ms);
    return ESP_OK;

}

/**
   * @brief 设置播放模式
   *
   * @param mode 播放模式
   * @return esp_err_t
*/
esp_err_t audio_player_set_mode(play_mode_t mode)
{
    xSemaphoreTake(g_player.mutex,portMAX_DELAY);
    g_player.play_mode=mode;
    xSemaphoreGive(g_player.mutex);
    const char *mode_str[] = {"SINGLE", "LOOP_ONE", "LOOP_ALL", "SHUFFLE"};
    ESP_LOGI(TAG, "Play mode set to: %s", mode_str[mode]);
    return ESP_OK;

}

/**
   * @brief 获取播放模式
   *
   * @return play_mode_t
*/
play_mode_t audio_player_get_play_mode(void)
{
    return g_player.play_mode;
}

 /**
   * @brief 获取当前状态
   *
   * @return audio_player_state_t
   */
audio_player_state_t audio_player_get_state(void)
{
    return g_player.state;
}

/**
   * @brief 获取当前播放文件路径
   *
   * @return const char* 文件路径，若未播放则返回 NULL
*/
const char* audio_player_get_current_file(void)
{
    if(g_player.current_file[0]=='\0')
    {
        return NULL;
    }
    return g_player.current_file;
}

/**
   * @brief 获取播放进度（百分比）
   *
   * @return uint8_t 0-100
   */
uint8_t audio_player_get_progress(void)
{
    if (!g_player.mutex) {
      return 0;
    }

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    uint8_t progress = wav_decoder_get_progress(&g_player.decoder);
    xSemaphoreGive(g_player.mutex);

    return progress;
}

 /**
   * @brief 获取当前播放时间（秒）
   *
   * @return uint32_t
   */
uint32_t audio_player_get_current_time(void)
{
    if (!g_player.mutex || g_player.decoder.header.byte_rate == 0) {
        return 0;
    }

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    uint32_t current_time = g_player.decoder.bytes_read / g_player.decoder.header.byte_rate;
    xSemaphoreGive(g_player.mutex);

    return current_time;
}

/**
   * @brief 获取当前位置（毫秒）
   *
   * @return uint32_t
*/
uint32_t audio_player_get_position_ms(void)
{
    if (!g_player.mutex || g_player.decoder.header.byte_rate == 0) {
        return 0;
    }

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    uint32_t position_ms = (g_player.decoder.bytes_read * 1000ULL) / g_player.decoder.header.byte_rate;
    xSemaphoreGive(g_player.mutex);

    return position_ms;
}

/**
   * @brief 获取总时长（秒）
   *
   * @return uint32_t
   */
uint32_t audio_player_get_duration(void)
{
    if (!g_player.mutex) {
        return 0;
    }

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    uint32_t duration = wav_decoder_get_duration(&g_player.decoder);
    xSemaphoreGive(g_player.mutex);

    return duration;
}

/**
   * @brief 获取总时长（毫秒）
   *
   * @return uint32_t
   */
uint32_t audio_player_get_duration_ms(void)
{
    if (!g_player.mutex || g_player.decoder.header.byte_rate == 0) {
        return 0;
    }

    xSemaphoreTake(g_player.mutex, portMAX_DELAY);
    uint32_t duration_ms = (g_player.decoder.total_bytes * 1000ULL) / g_player.decoder.header.byte_rate;
    xSemaphoreGive(g_player.mutex);

    return duration_ms;
}

  /**
   * @brief 注册事件回调
   *
   * @param callback 回调函数
   * @param user_data 用户数据
   * @return esp_err_t
   */
esp_err_t audio_player_register_callback(audio_player_event_cb_t callback, void *user_data)
{
    g_player.event_callback = callback;
    g_player.user_data = user_data;
    return ESP_OK;
}

esp_err_t audio_player_register_callback_ex(audio_player_event_ex_cb_t callback, void *user_data)
{
    g_player.event_callback_ex = callback;
    g_player.user_data = user_data;
    return ESP_OK;
}

 /**
   * @brief 反初始化音频播放器
   *
   * @return esp_err_t
   */
esp_err_t audio_player_deinit(void)
  {
    audio_player_stop();

    if (g_player.mutex) {
        vSemaphoreDelete(g_player.mutex);
        g_player.mutex = NULL;
    }

    ESP_LOGI(TAG, "Audio player deinitialized");
    return ESP_OK;
}