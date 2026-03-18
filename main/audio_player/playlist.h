#ifndef __PLAYLIST_H__
#define __PLAYLIST_H__

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>
#include "audio_player.h"

#define MAX_PLAYLIST_SIZE 100             //最大100个文件

typedef struct{
    char **files;              //文件路径数组
    int count;                //当前文件数量
    int capacity;            //数组容量
    int current_index;        //当前播放索引（-1表示无）
    play_mode_t mode;         //播放模式
    int *shuffle_order;       //随机播放顺序数组
    int shuffle_index;        //随机播放当前索引
}playlist_t;

/**
   * @brief 创建播放列表
   *
   * @param playlist 播放列表指针
   * @return esp_err_t
   */
esp_err_t playlist_create(playlist_t **playlist);

  /**
   * @brief 添加文件到播放列表
   *
   * @param playlist 播放列表
   * @param file_path 文件路径
   * @return esp_err_t
   */
esp_err_t playlist_add(playlist_t *playlist, const char *file_path);

  /**
   * @brief 从播放列表移除文件
   *
   * @param playlist 播放列表
   * @param index 索引
   * @return esp_err_t
   */
esp_err_t playlist_remove(playlist_t *playlist, int index);

  /**
   * @brief 清空播放列表
   *
   * @param playlist 播放列表
   * @return esp_err_t
   */
esp_err_t playlist_clear(playlist_t *playlist);

  /**
   * @brief 获取当前文件
   *
   * @param playlist 播放列表
   * @return const char* 文件路径，若无则返回 NULL
   */
const char* playlist_get_current(playlist_t *playlist);

  /**
   * @brief 获取下一首文件
   *
   * @param playlist 播放列表
   * @return const char* 文件路径，若无则返回 NULL
   */
const char* playlist_get_next(playlist_t *playlist);

  /**
   * @brief 获取上一首文件
   *
   * @param playlist 播放列表
   * @return const char* 文件路径，若无则返回 NULL
   */
const char* playlist_get_previous(playlist_t *playlist);

  /**
   * @brief 跳转到指定索引
   *
   * @param playlist 播放列表
   * @param index 索引
   * @return esp_err_t
   */
esp_err_t playlist_goto(playlist_t *playlist, int index);

  /**
   * @brief 设置播放模式
   *
   * @param playlist 播放列表
   * @param mode 播放模式
   * @return esp_err_t
   */
esp_err_t playlist_set_mode(playlist_t *playlist, play_mode_t mode);

  /**
   * @brief 获取播放列表大小
   *
   * @param playlist 播放列表
   * @return int 文件数量
   */
int playlist_get_count(playlist_t *playlist);

  /**
   * @brief 获取指定索引的文件路径
   *
   * @param playlist 播放列表
   * @param index 索引
   * @return const char* 文件路径，若索引无效则返回 NULL
   */
const char* playlist_get_file(playlist_t *playlist, int index);

  /**
   * @brief 销毁播放列表
   *
   * @param playlist 播放列表
   */
void playlist_destroy(playlist_t *playlist);




#endif