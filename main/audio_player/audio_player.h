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

typedef enum{
   PLAY_MODE_SIGNLE,        //单曲播放
   PLAY_MODE_LOOP_ONE,      //单曲循环
   PLAY_MODE_LOOP_ALL,      //列表循环
   PLAY_MODE_SHUFFLE,       //随机播放   
}play_mode_t;

typedef enum {
   PLAYBACK_END_NORMAL,    // 正常播放完成
   PLAYBACK_END_ERROR,     // 错误导致停止
   PLAYBACK_END_USER       // 用户主动停止
}playback_end_reason_t;

typedef struct {
   audio_player_state_t state;
   playback_end_reason_t end_reason;  // 仅当 state=STOPPED 时有效
   const char *file_path;              // 当前文件路径
   uint32_t position_ms;               // 当前位置（毫秒）
   uint32_t duration_ms;               // 总时长（毫秒）
}audio_player_event_t;

typedef void (*audio_player_event_cb_t)(audio_player_state_t state,void *user_data);
typedef void (*audio_player_event_ex_cb_t)(const audio_player_event_t *event,void *user_data);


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
   * @brief 注册扩展事件回调（提供更多事件信息）
   *
   * @param callback 扩展回调函数
   * @param user_data 用户数据
   * @return esp_err_t
   */
esp_err_t audio_player_register_callback_ex(audio_player_event_ex_cb_t callback,void *user_data);

 /**
   * @brief 获取当前音量
   *
   * @return uint8_t 0-100
   */
uint8_t audio_player_get_volume(void);

/**
   * @brief 设置播放模式
   *
   * @param mode 播放模式
   * @return esp_err_t
*/
esp_err_t audio_player_set_mode(play_mode_t mode);

/**
   * @brief 获取播放模式
   *
   * @return play_mode_t
*/
play_mode_t audio_player_get_play_mode(void);

/**
   * @brief 获取当前播放文件路径
   *
   * @return const char* 文件路径，若未播放则返回 NULL
*/
const char* audio_player_get_current_file(void);

/**
   * @brief 按毫秒跳转
   *
   * @param position_ms 目标位置（毫秒）
   * @return esp_err_t
*/
esp_err_t audio_player_seek_ms(uint32_t position_ms);

/**
   * @brief 获取当前位置（毫秒）
   *
   * @return uint32_t
*/
uint32_t audio_player_get_position_ms(void);

 /**
   * @brief 获取总时长（毫秒）
   *
   * @return uint32_t
   */
uint32_t audio_player_get_duration_ms(void);

/**
   * @brief 淡入淡出设置音量（平滑过渡）
   *
   * @param target_volume 目标音量 0-100
   * @param duration_ms 过渡时长（毫秒）
   * @return esp_err_t
   */
  esp_err_t audio_player_fade_volume(uint8_t target_volume, uint32_t duration_ms);

  /**
   * @brief 反初始化音频播放器
   *
   * @return esp_err_t
   */
esp_err_t audio_player_deinit(void);




#endif