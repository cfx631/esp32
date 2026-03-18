#!/bin/bash
# 手动创建最小的WAV文件头 + 静音数据

create_simple_wav() {
    local filename=$1
    local duration_sec=$2
    local sample_rate=16000
    local channels=2
    local bits_per_sample=16
    
    local num_samples=$((sample_rate * duration_sec))
    local data_size=$((num_samples * channels * bits_per_sample / 8))
    local file_size=$((data_size + 36))
    
    # 创建WAV文件头
    printf "RIFF" > "$filename"
    printf "\x$(printf '%02x' $((file_size & 0xFF)))" >> "$filename"
    printf "\x$(printf '%02x' $(((file_size >> 8) & 0xFF)))" >> "$filename"
    printf "\x$(printf '%02x' $(((file_size >> 16) & 0xFF)))" >> "$filename"
    printf "\x$(printf '%02x' $(((file_size >> 24) & 0xFF)))" >> "$filename"
    printf "WAVE" >> "$filename"
    printf "fmt " >> "$filename"
    printf "\x10\x00\x00\x00" >> "$filename"  # fmt chunk size = 16
    printf "\x01\x00" >> "$filename"  # audio format = 1 (PCM)
    printf "\x02\x00" >> "$filename"  # channels = 2
    printf "\x80\x3e\x00\x00" >> "$filename"  # sample rate = 16000
    printf "\x00\xfa\x00\x00" >> "$filename"  # byte rate = 64000
    printf "\x04\x00" >> "$filename"  # block align = 4
    printf "\x10\x00" >> "$filename"  # bits per sample = 16
    printf "data" >> "$filename"
    printf "\x$(printf '%02x' $((data_size & 0xFF)))" >> "$filename"
    printf "\x$(printf '%02x' $(((data_size >> 8) & 0xFF)))" >> "$filename"
    printf "\x$(printf '%02x' $(((data_size >> 16) & 0xFF)))" >> "$filename"
    printf "\x$(printf '%02x' $(((data_size >> 24) & 0xFF)))" >> "$filename"
    
    # 填充静音数据
    dd if=/dev/zero bs=$data_size count=1 >> "$filename" 2>/dev/null
    
    echo "Created: $filename"
}

create_simple_wav "test1.wav" 3
create_simple_wav "test2.wav" 3
create_simple_wav "test3.wav" 3
create_simple_wav "test4.wav" 3
create_simple_wav "test5.wav" 3

echo "All test WAV files created!"
ls -lh test*.wav
