#include "playlist.h"
#include "esp_log.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *TAG="playlist";

/**
   * @brief 创建播放列表
   *
   * @param playlist 播放列表指针
   * @return esp_err_t
   */
esp_err_t playlist_create(playlist_t **playlist)
{
    if(!playlist)
    {
        return ESP_ERR_INVALID_ARG;
    }

    *playlist=(playlist_t *)calloc(1,sizeof(playlist_t));
    if(!*playlist)
    {
        ESP_LOGE(TAG, "Failed to allocate playlist");
        return ESP_ERR_NO_MEM;
    }
    (*playlist)->capacity = MAX_PLAYLIST_SIZE;
    (*playlist)->files = (char **)calloc(MAX_PLAYLIST_SIZE, sizeof(char *));
    if (!(*playlist)->files) {
        free(*playlist);
        *playlist = NULL;
        ESP_LOGE(TAG, "Failed to allocate file array");
        return ESP_ERR_NO_MEM;
    }

    (*playlist)->shuffle_order = (int *)calloc(MAX_PLAYLIST_SIZE, sizeof(int));
    if (!(*playlist)->shuffle_order) {
        free((*playlist)->files);
        free(*playlist);
        *playlist = NULL;
        ESP_LOGE(TAG, "Failed to allocate shuffle array");
        return ESP_ERR_NO_MEM;
    }

    (*playlist)->count = 0;
    (*playlist)->current_index = -1;
    (*playlist)->mode = PLAY_MODE_SIGNLE;
    (*playlist)->shuffle_index = 0;

    srand(time(NULL));

    ESP_LOGI(TAG, "Playlist created");
    return ESP_OK;
}

//生成随机播放顺序
static void generate_shuffle_order(playlist_t *playlist)
{
    if(!playlist || playlist->count==0)
    {
        return;
    }
    for(int i=0;i<playlist->count;i++)
    {
        playlist->shuffle_order[i]=i;
    }
    for(int i=playlist->count-1;i>0;i--)
    {
        int j=rand() % (i+1);
        int temp=playlist->shuffle_order[i];
        playlist->shuffle_order[i]=playlist->shuffle_order[j];
        playlist->shuffle_order[j]=temp;
    }
    playlist->shuffle_index=0;
    ESP_LOGI(TAG,"Shuffle order generated");
}

/**
   * @brief 添加文件到播放列表
   *
   * @param playlist 播放列表
   * @param file_path 文件路径
   * @return esp_err_t
   */
esp_err_t playlist_add(playlist_t *playlist,const char *file_path)
{
    if(!playlist || !file_path)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if(playlist->count >= playlist->capacity)
    {
        ESP_LOGE(TAG,"Playlist is full");
        return ESP_ERR_NO_MEM;
    }
    
    playlist->files[playlist->count]=strdup(file_path);
    if(!playlist->files[playlist->count])
    {
        ESP_LOGE(TAG,"Failed to allocate file path");
        return ESP_ERR_NO_MEM;
    }

    playlist->count++;
    ESP_LOGI(TAG,"Added file: %s (total: %d)",file_path,playlist->count);

    if(playlist->mode == PLAY_MODE_SHUFFLE)
    {
        generate_shuffle_order(playlist);
    }
    return ESP_OK;
}

/**
 * @brief 从播放列表移除文件
 *
 * @param playlist 播放列表
 * @param index 索引
 * @return esp_err_t
 */
esp_err_t playlist_remove(playlist_t *playlist,int index)
{
    if(!playlist)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if(index<0 || index >=playlist->count)
    {
        ESP_LOGE(TAG,"Invalid index: %d",index);
        return ESP_ERR_INVALID_ARG;
    }
    free(playlist->files[index]);

    for(int i=index;i<playlist->count-1;i++)
    {
        playlist->files[i]=playlist->files[i+1];
    }

    playlist->count--;
    playlist->files[playlist->count]=NULL;

    if(playlist->current_index == index)
    {
        playlist->current_index=-1;
    }else if(playlist->current_index>index)
    {
        playlist->current_index--;
    }

    ESP_LOGI(TAG,"Removed file at index %d(remaining: %d)",index,playlist->count);

    if(playlist->mode == PLAY_MODE_SHUFFLE && playlist->count > 0)
    {
        generate_shuffle_order(playlist);
    }
    return ESP_OK;
}

/**
   * @brief 清空播放列表
   *
   * @param playlist 播放列表
   * @return esp_err_t
*/
esp_err_t playlist_clear(playlist_t *playlist)
{
    if(!playlist)
    {
        return ESP_ERR_INVALID_ARG;
    }

    for(int i=0;i<playlist->count;i++)
    {
        if(playlist->files[i])
        {
            free(playlist->files[i]);
            playlist->files[i]=NULL;
        }
    }

    playlist->count=0;
    playlist->current_index=-1;
    playlist->shuffle_index=0;

    ESP_LOGI(TAG,"Playlist cleared");
    return ESP_OK;
}

 /**
   * @brief 获取当前文件
   *
   * @param playlist 播放列表
   * @return const char* 文件路径，若无则返回 NULL
*/
const char* playlist_get_current(playlist_t *playlist)
{
    if(!playlist || playlist->current_index <0 || playlist->current_index >=playlist->count)
    {
        return NULL;
    }
    if (playlist->mode == PLAY_MODE_SHUFFLE) 
    {
        int actual_index = playlist->shuffle_order[playlist->current_index];
        return playlist->files[actual_index];
    }

    return playlist->files[playlist->current_index];
}

 /**
   * @brief 获取下一首文件
   *
   * @param playlist 播放列表
   * @return const char* 文件路径，若无则返回 NULL
*/
const char* playlist_get_next(playlist_t *playlist)
{
    if(!playlist || playlist->count==0)
    {
        return NULL;
    }
    switch (playlist->mode)
    {
        case PLAY_MODE_SIGNLE:        //单曲播放
            return NULL;
            break;
        case PLAY_MODE_LOOP_ONE:      //单曲循环
            if(playlist->current_index >=0)
            {
                return playlist->files[playlist->current_index];
            }
            playlist->current_index=0;
            return playlist->files[0];
            break;
        case PLAY_MODE_LOOP_ALL:      //列表循环
            if(playlist->current_index<0)
            {
                playlist->current_index=0;
            }else
            {
                playlist->current_index = (playlist->current_index + 1) % playlist->count;
            }
            return playlist->files[playlist->current_index];
            break;
        case PLAY_MODE_SHUFFLE:
            if (playlist->current_index < 0) {
                    generate_shuffle_order(playlist);
                    playlist->current_index = 0;
            } else {
                playlist->shuffle_index++;
                if (playlist->shuffle_index >= playlist->count) {
                    // 重新洗牌
                    generate_shuffle_order(playlist);
                }
                playlist->current_index = playlist->shuffle_index;
            }
            return playlist->files[playlist->shuffle_order[playlist->shuffle_index]];
            break;
            /* code */
        default:
            return NULL;
            break;
    }
}

/**
   * @brief 获取上一首文件
   *
   * @param playlist 播放列表
   * @return const char* 文件路径，若无则返回 NULL
*/
const char* playlist_get_previous(playlist_t * playlist)
{
    if(!playlist || playlist->count==0)
    {
        return NULL;
    }
    switch (playlist->mode)
    {
        case PLAY_MODE_SIGNLE:        //单曲播放
            return NULL;
            break;
        case PLAY_MODE_LOOP_ONE:      //单曲循环
            if(playlist->current_index >=0)
            {
                return playlist->files[playlist->current_index];
            }
            playlist->current_index=0;
            return playlist->files[0];
            break;
        case PLAY_MODE_LOOP_ALL:      //列表循环
            if(playlist->current_index<0)
            {
                playlist->current_index=playlist->count-1;
            }else
            {
                playlist->current_index--;
                if(playlist->current_index<0)
                {
                    playlist->current_index=playlist->count-1;
                }
            }
            return playlist->files[playlist->current_index];
            break;
        case PLAY_MODE_SHUFFLE:        //随机播放
            if (playlist->shuffle_index > 0) {
                playlist->shuffle_index--;
            } else {
                playlist->shuffle_index = playlist->count - 1;
            }
            playlist->current_index = playlist->shuffle_index;
            return playlist->files[playlist->shuffle_order[playlist->shuffle_index]];
            /* code */
        default:
            return NULL;
            break;
    }
}

/**
   * @brief 跳转到指定索引
   *
   * @param playlist 播放列表
   * @param index 索引
   * @return esp_err_t
*/
esp_err_t playlist_goto(playlist_t *playlist,int index)
{
    if(!playlist)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if(index<0 || index>=playlist->count)
    {
        ESP_LOGE(TAG,"Invalid index: %d",index);
        return ESP_ERR_INVALID_ARG;
    }
    playlist->current_index=index;
    if(playlist->mode==PLAY_MODE_SHUFFLE)
    {
        playlist->shuffle_index=index;
    }

    ESP_LOGI(TAG,"Jumped to index %d",index);
    return ESP_OK;
}

 /**
   * @brief 设置播放模式
   *
   * @param playlist 播放列表
   * @param mode 播放模式
   * @return esp_err_t
*/
esp_err_t playlist_set_mode(playlist_t *playlist,play_mode_t mode)
{
    if(!playlist)
    {
        return ESP_ERR_INVALID_ARG;
    }
    playlist->mode=mode;
    if(mode == PLAY_MODE_SHUFFLE && playlist->count>0)
    {
        generate_shuffle_order(playlist);
    }

    const char *mode_str[] = {"SINGLE", "LOOP_ONE", "LOOP_ALL", "SHUFFLE"};
    ESP_LOGI(TAG, "Play mode set to: %s", mode_str[mode]);

    return ESP_OK;
}


  /**
   * @brief 获取播放列表大小
   *
   * @param playlist 播放列表
   * @return int 文件数量
*/
int playlist_get_count(playlist_t *playlist)
{
    if (!playlist) {
        return 0;
    }
    return playlist->count;
}

/**
   * @brief 获取指定索引的文件路径
   *
   * @param playlist 播放列表
   * @param index 索引
   * @return const char* 文件路径，若索引无效则返回 NULL
   */
const char* playlist_get_file(playlist_t *playlist, int index)
{
    if (!playlist || index < 0 || index >= playlist->count) {
        return NULL;
    }
    return playlist->files[index];
}

/**
   * @brief 销毁播放列表
   *
   * @param playlist 播放列表
   */
void playlist_destroy(playlist_t *playlist)
{
    if (!playlist) {
        return;
    }

      // 清空所有文件
    playlist_clear(playlist);

      // 释放数组
    if (playlist->files) {
        free(playlist->files);
    }

    if (playlist->shuffle_order) {
        free(playlist->shuffle_order);
    }

      // 释放播放列表结构
    free(playlist);

    ESP_LOGI(TAG, "Playlist destroyed");
}