#include <cstdlib>
#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cmath>
#include "analyze.h"

struct WavHeader {
  // RIFF Header
  char     chunkID[4];       // "RIFF"
  uint32_t chunkSize;       // File size - 8 bytes
  char     format[4];        // "WAVE"
  
  // fmt Subchunk
  char     subchunk1ID[4];   // "fmt "
  uint32_t subchunk1Size;    // 16 for PCM
  uint16_t audioFormat;      // 1 for PCM
  uint16_t numChannels;      // 1 = Mono, 2 = Stereo
  uint32_t sampleRate;       // e.g., 44100
  uint32_t byteRate;         // sampleRate * numChannels * bitsPerSample/8
  uint16_t blockAlign;       // numChannels * bitsPerSample/8
  uint16_t bitsPerSample;    // 8, 16, 24, etc.
  
  // Data Subchunk
  char     subchunk2ID[4];   // "data"
  uint32_t subchunk2Size;    // NumSamples * numChannels * bitsPerSample/8
};

int main(int argc, char* argv[]) {
  for (int ai = 1; ai < argc; ai++) {
    WavHeader header;
    std::ifstream file(argv[ai], std::ios::binary);
    if (!file.is_open()) {
      std::cerr << "Could not open the file: " << argv[ai] << std::endl;
      continue;
    }
    file.read(reinterpret_cast<char*>(&header), sizeof(WavHeader));
    if (0 != std::memcmp(&header.chunkID, "RIFF", 4)) {
      std::cerr << argv[ai] << " not a RIFF file" << std::endl;
      continue;
    }
    if (0 != std::memcmp(&header.format, "WAVE", 4)) {
      std::cerr << argv[ai] << " not a WAVE file" << std::endl;
      continue;
    }
    if (header.subchunk2Size == 0) {
      std::cerr << "No audio" << std::endl;
      continue;
    }
    // std::cout << "File size: " << header.chunkSize + 8 << " bytes for " << argv[ai] << std::endl;
    // std::cout << "bits per sample: " << header.bitsPerSample << std::endl;
    std::vector<uint8_t> audioData(header.subchunk2Size);
    std::vector<float> samples;
    file.read(reinterpret_cast<char*>(audioData.data()), header.subchunk2Size);
    // rawData = reinterpet_cast<
    if (header.bitsPerSample == 8) {
      for (auto byte : audioData) {
        samples.push_back((static_cast<float>(byte) - 128.0f)/128.0f);
      }
    } else if (header.bitsPerSample == 16) {
      int16_t* raw = reinterpret_cast<int16_t*>(audioData.data());
      size_t count = audioData.size() / 2;
      for (int i = 1; i < count; i++) {
        samples.push_back(static_cast<float>(raw[i])/32768.0f);
      }
    } else if (header.bitsPerSample == 24) {
      for (int i = 0; i < header.subchunk2Size; i += 3) {
        int sample = 0;
        for (int j = 0; j < 3; j++) {
          sample |= audioData[i+j] << j*8;
        }
        if (sample & 0x800000) {
          sample |= 0xFF000000;
        }
        samples.push_back(static_cast<float>(sample)/8388608.0f);
      }
    } else if (header.bitsPerSample == 32) {
      float_t* raw = reinterpret_cast<float*>(audioData.data());
      size_t count = audioData.size() / 4;
      for (int i = 1; i < count; i++) {
        samples.push_back(raw[i]);
      }
    }
    float max = std::abs(samples[0]);
    for (auto sample : samples) {
      float abs = std::abs(sample);
      if (abs > max) max = abs;
    }
    // std::cout << "Max: " << max << ";" << std::endl;
    for (auto& sample : samples) {
      sample = sample/max;
    }
    for (auto sample : samples) {
      if (std::abs(sample) > max) max = std::abs(sample);
    }
    // std::cout << "Max: " << max << ";" << std::endl;
    std::vector<float> leftSamples, rightSamples;
    if (header.numChannels == 1) {
      leftSamples = rightSamples = samples;
    } else if (header.numChannels == 2) {
      bool left = true;
      for (auto sample : samples) {
        (left ? leftSamples : rightSamples).push_back(sample);
        left = !left;
      }
    } else {
      std::cerr << "This doesn't support wavs with more than 2 channels" << std::endl;
    }
    analyze(leftSamples.data(), leftSamples.size(), header.sampleRate);
    // std::cout << 
    if (header.numChannels == 2) analyze(rightSamples.data(), rightSamples.size(), header.sampleRate);
  }
  return 0;
}
