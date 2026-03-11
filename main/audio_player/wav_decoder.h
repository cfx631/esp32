#ifndef __WAV_DECODER_H__
#define __WAV_DECODER_H__

#include <stdint.h>
#include "esp_err.h"

//WAV文件头结构体
typedef struct{
    //RIFF块
    char riff_id[4];               // "RIFF"
    uint32_t riff_size;            // 文件大小-8
    char wav_id[4];                // "WAVE"
    //fmt子块
    char fmt_id[4];                // "fmt "
    uint32_t fmt_size;             // fmt块大小（通常16）
    uint16_t audio_format;         // 音频格式（1=PCM）
    uint16_t num_channels;         // 声道数（1=单声道，2=立体声）
    uint32_t sample_rate;          // 采样率（如44100, 48000）
    uint32_t byte_rate;            // 字节率 = 采样率 * 声道数 * 位深/8
    uint16_t block_align;          // 块对齐 = 声道数 * 位深/8
    uint16_t bits_per_sample;      // 位深（8, 16, 24, 32）
    //data块
    char data_id[4];               // "data"
    uint32_t data_size;            // PCM数据大小
}wav_header_t;

typedef struct 
{
    FILE *fp;                      //文件指针
    wav_header_t header;           //WAV头信息
    uint32_t data_offset;          //PCM数据起始位置
    uint32_t bytes_read;           //已读取字节数
    uint32_t total_bytes;          //总字节数
}wav_decoder_t;

 /**
   * @brief 打开WAV文件并解析头部
   *
   * @param decoder WAV解码器上下文
   * @param file_path 文件路径
   * @return esp_err_t
   */
esp_err_t wav_decoder_open(wav_decoder_t* decoder, const char *file_path);

/**
    * @brief 读取PCM数据
    *
    * @param decoder WAV解码器上下文
    * @param buffer 数据缓冲区
    * @param size 要读取的字节数
    * @param bytes_read 实际读取的字节数
    * @return esp_err_t
*/
esp_err_t wav_decoder_read(wav_decoder_t *decoder, uint8_t *buffer, size_t size, size_t *bytes_read);

  /**
   * @brief 跳转到指定位置（秒）
   *
   * @param decoder WAV解码器上下文
   * @param seconds 秒数
   * @return esp_err_t
   */
esp_err_t wav_decoder_seek(wav_decoder_t *decoder, uint32_t seconds);

  /**
   * @brief 获取播放进度（百分比）
   *
   * @param decoder WAV解码器上下文
   * @return uint8_t 0-100
   */
uint8_t wav_decoder_get_progress(wav_decoder_t *decoder);

  /**
   * @brief 获取总时长（秒）
   *
   * @param decoder WAV解码器上下文
   * @return uint32_t
   */
uint32_t wav_decoder_get_duration(wav_decoder_t *decoder);

  /**
   * @brief 关闭WAV文件
   *
   * @param decoder WAV解码器上下文
   * @return esp_err_t
   */
esp_err_t wav_decoder_close(wav_decoder_t *decoder);



#endif
