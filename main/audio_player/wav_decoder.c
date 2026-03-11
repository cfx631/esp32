#include "wav_decoder.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

static const char *TAG="wav_decoder";

/**
   * @brief 打开WAV文件并解析头部
   *
   * @param decoder WAV解码器上下文
   * @param file_path 文件路径
   * @return esp_err_t
   */

//打开wav文件
esp_err_t wav_decoder_open(wav_decoder_t* decoder, const char *file_path)
{
    memset(decoder,0,sizeof(wav_decoder_t));
    //打开文件
    decoder->fp=fopen(file_path,"rb");
    if(!decoder->fp)
    {
        ESP_LOGI(TAG,"Failed to open file: %s",file_path);
        return ESP_FAIL;
    }
    //读取RIFF文件头
    if(fread(&decoder->header.riff_id,1,4,decoder->fp)!=4 ||
       fread(&decoder->header.riff_size,1,4,decoder->fp)!=4 ||
       fread(&decoder->header.wav_id,1,4,decoder->fp)!=4)
    {
        ESP_LOGI(TAG,"Failed to read RIFF header");
        fclose(decoder->fp);
        return ESP_FAIL;
    }
    //验证RIFF和WAVE标识
    if(memcmp(decoder->header.riff_id,"RIFF",4)!=0 || 
       memcmp(decoder->header.wav_id,"WAVE",4)!=0)
    {
        ESP_LOGI(TAG,"Not a valid WAL file");
        fclose(decoder->fp);
        return ESP_FAIL;
    }
    //查找fmt块
    char chunk_id[4];
    uint32_t chunk_size;
    bool fmt_found=false;

    while(fread(chunk_id,1,4,decoder->fp)==4)
    {
        fread(&chunk_size,1,4,decoder->fp);
        if(memcmp(chunk_id,"fmt ",4)==0)
        {
            //读取fmt块
            fread(&decoder->header.audio_format,1,2,decoder->fp);
            fread(&decoder->header.num_channels,1,2,decoder->fp);
            fread(&decoder->header.sample_rate,1,4,decoder->fp);
            fread(&decoder->header.byte_rate,1,4,decoder->fp);
            fread(&decoder->header.block_align,1,2,decoder->fp);
            fread(&decoder->header.bits_per_sample,1,2,decoder->fp);

            if(chunk_size>16)
            {
                fseek(decoder->fp,chunk_size-16,SEEK_CUR);  //将文件指针 decoder->fp 从当前位置向后移动 chunk_size - 16 个字节。
            }
            memcpy(decoder->header.fmt_id,"fmt ",4);
            decoder->header.fmt_size=chunk_size;
            fmt_found=true;
        }else if(memcmp(chunk_id,"data",4)==0)
        {
            //读取data块
            memcpy(decoder->header.data_id,"data",4);
            decoder->header.data_size=chunk_size;
            decoder->data_offset=ftell(decoder->fp);    //用于获取文件流的当前读写位置
            decoder->total_bytes=chunk_size;
            break;
        }
        else
        {
            //跳过未知块
            fseek(decoder->fp,chunk_size,SEEK_CUR);
        }
    }
    if(!fmt_found || decoder->data_offset==0)
    {
        ESP_LOGI(TAG,"Invalid WAV file structure");
        fclose(decoder->fp);
        return ESP_FAIL;
    }
    //验证音视频格式是不是PCM
    if(decoder->header.audio_format !=1)
    {
        ESP_LOGI(TAG,"Only PCM format is supported (format=%d)",decoder->header.audio_format);
        fclose(decoder->fp);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG,"WAV_Info:");
    ESP_LOGI(TAG,"  Sample Rate: %lu Hz",decoder->header.sample_rate);
    ESP_LOGI(TAG,"  Channels: %d",decoder->header.num_channels);
    ESP_LOGI(TAG,"  Bits per Sample: %d",decoder->header.bits_per_sample);
    ESP_LOGI(TAG,"  Data Size: %lu bytes",decoder->header.data_size);
    ESP_LOGI(TAG,"  Duration: %lu seconds",wav_decoder_get_duration(decoder));

    return ESP_OK;
}

/**
    * @brief 读取PCM数据
    *
    * @param decoder WAV解码器上下文
    * @param buffer 数据缓冲区
    * @param size 要读取的字节数
    * @param bytes_read 实际读取的字节数
    * @return esp_err_t
*/
esp_err_t wav_decoder_read(wav_decoder_t *decoder,uint8_t *buffer,size_t size,size_t *bytes_read)
{
    uint32_t remainning=decoder->total_bytes-decoder->bytes_read;
    size_t to_read=(size<remainning) ? size : remainning;

    if(to_read == 0)
    {
        *bytes_read=0;
        return ESP_OK;
    }

    size_t actual_read =fread(buffer,1,to_read,decoder->fp);
    decoder->bytes_read +=actual_read;

    if(bytes_read)
    {
        *bytes_read=actual_read;
    }
    return ESP_OK;
}

 /**
   * @brief 跳转到指定位置（秒）
   *
   * @param decoder WAV解码器上下文
   * @param seconds 秒数
   * @return esp_err_t
   */
esp_err_t wav_decoder_seek(wav_decoder_t *decoder, uint32_t seconds)
{
    if (!decoder || !decoder->fp) {
        return ESP_ERR_INVALID_ARG;
    }

    // 计算字节偏移
    uint32_t byte_offset = seconds * decoder->header.byte_rate;

    // 对齐到块边界
    byte_offset = (byte_offset / decoder->header.block_align) * decoder->header.block_align;

    if (byte_offset > decoder->total_bytes) {
        byte_offset = decoder->total_bytes;
    }

    // 跳转
    if (fseek(decoder->fp, decoder->data_offset + byte_offset, SEEK_SET) != 0) {
        ESP_LOGE(TAG, "Seek failed");
        return ESP_FAIL;
    }

    decoder->bytes_read = byte_offset;
    return ESP_OK;
}
 /**
   * @brief 获取播放进度（百分比）
   *
   * @param decoder WAV解码器上下文
   * @return uint8_t 0-100
   */
uint8_t wav_decoder_get_progress(wav_decoder_t *decoder)
{
    if (!decoder || decoder->total_bytes == 0) {
        return 0;
    }

    return (decoder->bytes_read * 100) / decoder->total_bytes;
}
/**
   * @brief 获取总时长（秒）
   *
   * @param decoder WAV解码器上下文
   * @return uint32_t
   */
uint32_t wav_decoder_get_duration(wav_decoder_t *decoder)
{
    if (!decoder || decoder->header.byte_rate == 0) {
        return 0;
    }

    return decoder->total_bytes / decoder->header.byte_rate;
}
 /**
   * @brief 关闭WAV文件
   *
   * @param decoder WAV解码器上下文
   * @return esp_err_t
   */
esp_err_t wav_decoder_close(wav_decoder_t *decoder)
{
    if (!decoder) {
        return ESP_ERR_INVALID_ARG;
    }

    if (decoder->fp) {
        fclose(decoder->fp);
        decoder->fp = NULL;
    }

    return ESP_OK;
}