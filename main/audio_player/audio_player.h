#ifndef __AUDIO_PLAYER_H__
#define __AUDIO_PLAYER_H__

#include "esp_err.h"
#include <stdint.h>

typedef enum{
    AUDIO_PLAYER_STATE_IDLE,      //空闲   
    AUDIO_PLAYER_STATE_PLAYING,   //播放中
    AUDIO_PLAYER_STATE_PAUSED,    //暂停
    AUDIO_PLAYER_STATE_STOPPED,   //停止  
}audio_player_state_t;

typedef void (*audio_player_event_cb_t)(audio_player_state_t state,void *user_data);


/**
   * @brief 初始化音频播放器
   *
   * @return esp_err_t
   */
esp_err_t audio_player_init(void);

  /**
   * @brief 播放WAV文件
   *
   * @param file_path 文件路径（如 "/sdcard/music.wav"）
   * @return esp_err_t
   */
esp_err_t audio_player_play(const char *file_path);

  /**
   * @brief 暂停播放
   *
   * @return esp_err_t
   */
esp_err_t audio_player_pause(void);

  /**
   * @brief 恢复播放
   *
   * @return esp_err_t
   */
esp_err_t audio_player_resume(void);

  /**
   * @brief 停止播放
   *
   * @return esp_err_t
   */
esp_err_t audio_player_stop(void);

  /**
   * @brief 跳转到指定位置
   *
   * @param seconds 秒数
   * @return esp_err_t
   */
esp_err_t audio_player_seek(uint32_t seconds);

  /**
   * @brief 设置音量（0-100）
   *
   * @param volume 音量值
   * @return esp_err_t
   */
esp_err_t audio_player_set_volume(uint8_t volume);

  /**
   * @brief 获取当前状态
   *
   * @return audio_player_state_t
   */
audio_player_state_t audio_player_get_state(void);

  /**
   * @brief 获取播放进度（百分比）
   *
   * @return uint8_t 0-100
   */
uint8_t audio_player_get_progress(void);

  /**
   * @brief 获取当前播放时间（秒）
   *
   * @return uint32_t
   */
uint32_t audio_player_get_current_time(void);

  /**
   * @brief 获取总时长（秒）
   *
   * @return uint32_t
   */
uint32_t audio_player_get_duration(void);

  /**
   * @brief 注册事件回调
   *
   * @param callback 回调函数
   * @param user_data 用户数据
   * @return esp_err_t
   */
esp_err_t audio_player_register_callback(audio_player_event_cb_t callback, void *user_data);

  /**
   * @brief 反初始化音频播放器
   *
   * @return esp_err_t
   */
esp_err_t audio_player_deinit(void);




#endif