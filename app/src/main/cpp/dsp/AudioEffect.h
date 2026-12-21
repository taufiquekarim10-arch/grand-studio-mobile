#pragma once

#include <cstddef>

namespace grand {

class AudioEffect {
public:
    virtual ~AudioEffect() = default;
    virtual void prepare(int sampleRate) = 0;
    virtual void process(float* monoBuffer, size_t numFrames) = 0;
    virtual void setEnabled(bool enabled) = 0;
    virtual bool isEnabled() const = 0;
};

} // namespace grand
