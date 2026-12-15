// See sink.h.
#include "dream/audio/sink.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace dream::audio {

Sink::~Sink() {
    close();
}

bool Sink::open(unsigned rate, bool paced) {
    close();
    const char* mode = std::getenv("DREAM_AUDIO_BACKPRESSURE");
    paced_ = paced && (!mode || *mode != '0');
    low_ = false;
    priming_ = paced_ && target > 0;
    pushed = dropped = blocks = underruns = 0;
    ratio = 1.0f;
    error_.clear();
    // SDL_Init is safe to call again when the window has already initialised the video subsystem;
    // each subsystem is counted separately.
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        error_ = std::string("SDL_InitSubSystem(audio): ") + SDL_GetError();
        return false;
    }
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = static_cast<int>(rate);
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream_) {
        error_ = std::string("SDL_OpenAudioDeviceStream: ") + SDL_GetError();
        return false;
    }
    // A device opened this way starts paused, so that an application can queue something before
    // the first sample is due.
    if (!priming_ && !SDL_ResumeAudioStreamDevice(stream_)) {
        error_ = std::string("SDL_ResumeAudioStreamDevice: ") + SDL_GetError();
        close();
        return false;
    }
    block_.reserve(kBlockFrames * 2);
    return true;
}

void Sink::close() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    block_.clear();
}

unsigned Sink::queued_samples() const {
    if (!stream_)
        return 0;
    const int bytes = SDL_GetAudioStreamQueued(stream_);
    if (bytes <= 0)
        return 0;
    return static_cast<unsigned>(bytes) / 4u;  // 16-bit stereo
}

void Sink::push(std::int16_t left, std::int16_t right) {
    if (!stream_)
        return;
    block_.push_back(left);
    block_.push_back(right);
    ++pushed;
    if (block_.size() < kBlockFrames * 2)
        return;
    unsigned queued = queued_samples();
    // Let a slower device drain before discarding an entire 512-frame block.
    // Only opt in for paced playback. Bound the wait if a device disconnects.
    if (paced_ && !priming_ && target && queued > target + kBlockFrames * 2) {
        const auto start = SDL_GetTicks();
        while (queued > target + kBlockFrames && SDL_GetTicks() - start < 25) {
            SDL_Delay(1);
            queued = queued_samples();
        }
    }
    low_ = queued + kBlockFrames < 1792;
    // Ran dry since the last block (not counting the very first fill): something was audible.
    if (queued == 0 && blocks > 0 && !priming_) {
        ++underruns;
        // A stall emptied the queue. Restore a cushion before starting the device again.
        if (paced_ && target > 0)
            priming_ = SDL_PauseAudioStreamDevice(stream_);
    }
    if (!priming_ && rate_control && target > 0) {
        // Proportional control on the queue error, clamped. Above target: play slightly faster.
        const float error = (static_cast<float>(queued) - static_cast<float>(target)) /
                            static_cast<float>(target);
        float r = 1.0f + std::clamp(error * max_skew, -max_skew, max_skew);
        if (std::abs(r - ratio) > 0.0002f) {
            SDL_SetAudioStreamFrequencyRatio(stream_, r);
            ratio = r;
        }
    }
    // The guest is far ahead of the device: throw this block away rather than let the delay
    // between what is on screen and what is heard grow without limit. Dropping is audible once,
    // whereas a queue that only grows is audible for the rest of the run.
    if (queued > high_water) {
        if (std::getenv("DREAM_AUDIO_TRACE"))
            std::fprintf(stderr, "audio: drop at %llu ms, %u queued\n",
                         static_cast<unsigned long long>(SDL_GetTicks()), queued);
        dropped += kBlockFrames;
        block_.clear();
        return;
    }
    flush();
}

void Sink::flush() {
    if (!stream_ || block_.empty())
        return;
    const int bytes = static_cast<int>(block_.size() * sizeof(std::int16_t));
    if (!SDL_PutAudioStreamData(stream_, block_.data(), bytes)) {
        dropped += block_.size() / 2;
        block_.clear();
        return;
    }
    // Start with a buffered queue instead of asking the device to play the first
    // 512 samples while the game is still loading.
    if (priming_ && queued_samples() >= std::min(target, high_water)) {
        if (!SDL_ResumeAudioStreamDevice(stream_)) {
            error_ = SDL_GetError();
            std::fprintf(stderr, "audio: resume failed: %s\n", error_.c_str());
            close();
            return;
        }
        priming_ = false;
    }
    ++blocks;
    block_.clear();
}

}  // namespace dream::audio
