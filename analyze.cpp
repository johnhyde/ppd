#include <functional>
#include <iostream>
#include <cmath>
#include <vector>
#include <array>
#include <tuple>
#include <arm_math.h>
#include "analyze.h"

const uint downSample = 4;

void analyze(float* samples, size_t count, uint32_t sampleRate) {
  if (count < 4096) return;
  arm_rfft_fast_instance_f32 fft;
  arm_rfft_fast_init_4096_f32(&fft);
  std::vector<std::array<float, 4096>> outs;
  std::vector<std::tuple<size_t, std::array<float, 2048>>> amps;
  for (size_t i = 0; i <= count - 4096*downSample; i += 4096) {
    if (i + 4096*downSample >= count) i = count - 4096*downSample;
    // chunks.push_back(samples + i);
    float* buf = samples + i;
    float in[4096];
    std::array<float, 4096> out;
    for (int j = 0; j < 4096; j++) {
      in[j] = buf[i + j*downSample];
    }
    arm_rfft_fast_f32(&fft, in, out.data(), 0);
    outs.push_back(out);
    std::array<float, 2048> amp;
    for (int i = 2; i < out.size(); i += 2) {
      amp[i/2 - 1] = std::sqrt(std::pow(out[i], 2) + std::pow(out[i+1], 2));
    }
    amp[2047] = out[1];
    amps.emplace_back(i, amp);
  }
  std::cout << "Sample, Avg, ";
  for (int i = 0; i < 2048; i++) {
    float freq = (sampleRate/(2.0f*downSample))/2048.0f*(i+1);
    std::cout << static_cast<int>(freq) << "Hz" << ", ";
  }
  std::cout << std::endl;
  for (auto [sample, amp] : amps) {
    // std::cout << out[0] << ", ";
    float avg = 0.0f;
    for (auto a : amp) {
      avg += a;
    }
    avg = avg / amp.size();
    std::cout << sample << ", "<< avg;
    bool firstPrinted = true;
    for (int i = 0; i < amp.size(); i++) {
      // if (amp[i] < avg) continue;
      // if (i > 0 && amp[i] <= amp[i-1]) continue;
      // bool last = i >= (amp.size() - 1);
      // if (!last && amp[i] <= amp[i+1]) continue;
      // float freq = (sampleRate/2.0f)/2048.0f*(i+1);
      std::cout << ", " << amp[i];
      firstPrinted = false;
    }
    std::cout << std::endl;
  }
}
