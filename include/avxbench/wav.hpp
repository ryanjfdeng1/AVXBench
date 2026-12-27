#pragma once

#include <string>
#include <vector>

namespace avxbench {

struct AudioBuffer {
    std::vector<float> samples;
    int sample_rate = 0;
    int channels = 0;

    double duration_seconds() const;
};

// Stage 1 deliberately accepts canonical 16 kHz, mono, PCM16 WAV input.
AudioBuffer load_pcm16_wav(const std::string& path);

}  // namespace avxbench
