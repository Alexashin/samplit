#include "NoteScheduler.h"

#include <algorithm>
#include <cmath>

namespace samplit
{
    void NoteScheduler::reset() noexcept
    {
        count = 0;
        for (auto& ch : lastOnDue)
            ch.fill (INT64_MIN);
        lastOnInit = true;
    }

    uint32_t NoteScheduler::nextRandom() noexcept
    {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return rng;
    }

    int64_t NoteScheduler::scheduleOn (int channel, int note, int64_t at, float amount) noexcept
    {
        if (! lastOnInit)
            reset();
        int64_t due = at;
        if (amount > 0.0f)
        {
            const double unit = (double) (nextRandom() >> 8) / (double) (1u << 24);      // 0..1
            due += (int64_t) std::floor (unit * (double) kMaxDelayMs * 0.001 * sampleRate * (double) std::min (amount, 1.0f));
        }
        if (channel >= 1 && channel <= 16 && note >= 0 && note < 128)
            lastOnDue[(size_t) (channel - 1)][(size_t) note] = due;
        return due;
    }

    int64_t NoteScheduler::scheduleOff (int channel, int note, int64_t at) noexcept
    {
        if (! lastOnInit)
            reset();
        if (channel >= 1 && channel <= 16 && note >= 0 && note < 128)
            return std::max (at, lastOnDue[(size_t) (channel - 1)][(size_t) note]);
        return at;
    }

    int NoteScheduler::velocityShift (float amount) noexcept
    {
        if (amount <= 0.0f)
            return 0;
        const int span = (int) std::lround ((double) kMaxVelocityShift * (double) std::min (amount, 1.0f));
        if (span <= 0)
            return 0;
        return (int) (nextRandom() % (uint32_t) (2 * span + 1)) - span;
    }

    bool NoteScheduler::push (const Event& e) noexcept
    {
        if (count >= kCapacity)
            return false;
        pending[(size_t) count++] = e;
        return true;
    }

    int NoteScheduler::collect (int64_t limit, Event* out, int cap) noexcept
    {
        int n = 0, keep = 0;
        for (int i = 0; i < count; ++i)
        {
            if (pending[(size_t) i].due < limit && n < cap)
                out[n++] = pending[(size_t) i];
            else
                pending[(size_t) keep++] = pending[(size_t) i];
        }
        count = keep;
        return n;
    }
}
