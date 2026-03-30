#include <iostream>
#include <vector>
#include <array>
#include <arm_math.h>
#include "analyze.h"

void analyze(float* samples, size_t count) {
  if (count < 4096) return;
  arm_rfft_fast_instance_f32 fft;
  arm_rfft_fast_init_4096_f32(&fft);
  std::vector<std::array<float, 4096>> outs;
  for (size_t i = 0; i < count; i += 4096) {
    if (i + 4096 >= count) i = count - 4096;
    // chunks.push_back(samples + i);
    float* buf = samples + i;
    std::array<float, 4096> out;
    arm_rfft_fast_f32(&fft, buf, out.data(), 0);
    outs.push_back(out);
  }
  for (auto out : outs) {
    std::cout << out[0] << ", ";
    // for (auto s : out) {
      
    // }
  }
  std::cout << std::endl;
}
