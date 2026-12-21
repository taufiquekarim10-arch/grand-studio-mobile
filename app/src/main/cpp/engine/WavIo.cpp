#include "WavIo.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace grand {

static void writeLe32(uint8_t* dst, uint32_t v) {
    dst[0] = static_cast<uint8_t>(v & 0xFF);
    dst[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
    dst[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
    dst[3] = static_cast<uint8_t>((v >> 24) & 0xFF);
}

static void writeLe16(uint8_t* dst, uint16_t v) {
    dst[0] = static_cast<uint8_t>(v & 0xFF);
    dst[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
}

bool WavWriter::writeStereo16(
    const std::string& path,
    const float* interleavedStereo,
    size_t numFrames,
    int sampleRate
) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;

    const uint16_t channels = 2;
    const uint16_t bitsPerSample = 16;
    const uint32_t byteRate = static_cast<uint32_t>(sampleRate) * channels * (bitsPerSample / 8);
    const uint16_t blockAlign = channels * (bitsPerSample / 8);
    const uint32_t dataSize = static_cast<uint32_t>(numFrames * channels * sizeof(int16_t));
    const uint32_t riffSize = 36 + dataSize;

    uint8_t header[44] = {};
    header[0] = 'R'; header[1] = 'I'; header[2] = 'F'; header[3] = 'F';
    writeLe32(header + 4, riffSize);
    header[8] = 'W'; header[9] = 'A'; header[10] = 'V'; header[11] = 'E';
    header[12] = 'f'; header[13] = 'm'; header[14] = 't'; header[15] = ' ';
    writeLe32(header + 16, 16);
    writeLe16(header + 20, 1); // PCM
    writeLe16(header + 22, channels);
    writeLe32(header + 24, static_cast<uint32_t>(sampleRate));
    writeLe32(header + 28, byteRate);
    writeLe16(header + 32, blockAlign);
    writeLe16(header + 34, bitsPerSample);
    header[36] = 'd'; header[37] = 'a'; header[38] = 't'; header[39] = 'a';
    writeLe32(header + 40, dataSize);

    if (std::fwrite(header, 1, 44, f) != 44) {
        std::fclose(f);
        return false;
    }

    constexpr size_t kChunk = 2048;
    std::vector<int16_t> pcm(kChunk * 2);
    size_t written = 0;

    while (written < numFrames) {
        size_t count = std::min(kChunk, numFrames - written);
        for (size_t i = 0; i < count * 2; ++i) {
            float s = std::clamp(interleavedStereo[written * 2 + i], -1.0f, 1.0f);
            pcm[i] = static_cast<int16_t>(std::lrintf(s * 32767.0f));
        }
        if (std::fwrite(pcm.data(), sizeof(int16_t), count * 2, f) != count * 2) {
            std::fclose(f);
            return false;
        }
        written += count;
    }

    std::fclose(f);
    return true;
}

} // namespace grand
