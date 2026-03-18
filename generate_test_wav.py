import wave
import struct
import math

def generate_wav(filename, frequency, duration_sec, sample_rate=16000):
    """生成16kHz 16bit 立体声 WAV文件"""
    num_samples = sample_rate * duration_sec
    with wave.open(filename, 'w') as wav_file:
        wav_file.setnchannels(2)
        wav_file.setsampwidth(2)
        wav_file.setframerate(sample_rate)
        for i in range(num_samples):
            value = int(32767 * 0.3 * math.sin(2 * math.pi * frequency * i / sample_rate))
            packed_value = struct.pack('<hh', value, value)
            wav_file.writeframes(packed_value)
    print(f"Generated: {filename} ({duration_sec}s, {frequency}Hz)")

print("Generating test WAV files...")
generate_wav('test1_440hz.wav', 440, 3)
generate_wav('test2_523hz.wav', 523, 3)
generate_wav('test3_659hz.wav', 659, 3)
generate_wav('test4_784hz.wav', 784, 3)
generate_wav('test5_880hz.wav', 880, 3)
print("\nAll test files generated!")
print("Copy these .wav files to SD card root directory for testing.")
