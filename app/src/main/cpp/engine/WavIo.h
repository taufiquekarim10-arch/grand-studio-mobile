#pragma once

#include <cstddef>
#include <string>

namespace grand {

class WavWriter {
public:
    static bool writeStereo16(
        const std::string& path,
        const float* interleavedStereo,
        size_t numFrames,
        int sampleRate
    );
};

} // namespace grand
