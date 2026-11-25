#include "NoteScheduler.h"

#include <catch2/catch_test_macros.hpp>

using namespace samplit;

TEST_CASE ("scheduler: amount 0 changes nothing", "[humanize]")
{
    NoteScheduler s;
    s.setSampleRate (44100.0);
    for (int i = 0; i < 200; ++i)
    {
        CHECK (s.scheduleOn (1, 40, 1000 + i, 0.0f) == 1000 + i);
        CHECK (s.velocityShift (0.0f) == 0);
    }
}

TEST_CASE ("scheduler: delay only late, within 10 ms; velocity within 8", "[humanize]")
{
    NoteScheduler s;
    s.setSampleRate (44100.0);
    s.setSeed (7);
    int64_t maxDelay = 0;
    int minShift = 0, maxShift = 0;
    for (int i = 0; i < 5000; ++i)
    {
        const auto due = s.scheduleOn (1, 36, 5000, 1.0f);
        CHECK (due >= 5000);
        maxDelay = std::max<int64_t> (maxDelay, due - 5000);
        const int sh = s.velocityShift (1.0f);
        minShift = std::min (minShift, sh);
        maxShift = std::max (maxShift, sh);
    }
    CHECK (maxDelay <= 441);
    CHECK (maxDelay > 300);                 // диапазон действительно используется
    CHECK (minShift >= -NoteScheduler::kMaxVelocityShift);
    CHECK (maxShift <= NoteScheduler::kMaxVelocityShift);
    CHECK (minShift < -5);
    CHECK (maxShift > 5);

    // Половина кривости: не больше половины
    for (int i = 0; i < 2000; ++i)
    {
        CHECK (s.scheduleOn (1, 36, 0, 0.5f) <= 221);
        CHECK (std::abs (s.velocityShift (0.5f)) <= 4);
    }
}

TEST_CASE ("scheduler: Note Off never before its delayed Note On", "[humanize]")
{
    NoteScheduler s;
    s.setSampleRate (48000.0);
    s.setSeed (3);
    for (int i = 0; i < 500; ++i)
    {
        const auto on = s.scheduleOn (2, 50, 1000, 1.0f);
        const auto off = s.scheduleOff (2, 50, 1000);       // Off в тот же сэмпл, что исходный On
        CHECK (off >= on);
        CHECK (s.scheduleOff (2, 51, 1000) == 1000);        // другая нота не задета
    }
}

TEST_CASE ("scheduler: pending events cross block borders in order", "[humanize]")
{
    NoteScheduler s;
    NoteScheduler::Event a, b, c;
    a.due = 1100; a.seq = s.nextSeq();
    b.due = 1100; b.seq = s.nextSeq(); b.kind = NoteScheduler::Kind::NoteOff;
    c.due = 2500; c.seq = s.nextSeq();
    REQUIRE (s.push (c));
    REQUIRE (s.push (b));
    REQUIRE (s.push (a));

    NoteScheduler::Event out[8];
    CHECK (s.collect (1000, out, 8) == 0);
    CHECK (s.pendingCount() == 3);
    CHECK (s.collect (2000, out, 8) == 2);
    CHECK (s.pendingCount() == 1);
    CHECK (s.collect (3000, out, 8) == 1);
    CHECK (out[0].due == 2500);
}

TEST_CASE ("scheduler: overflow reports failure, clear empties", "[humanize]")
{
    NoteScheduler s;
    NoteScheduler::Event e;
    for (int i = 0; i < NoteScheduler::kCapacity; ++i)
        REQUIRE (s.push (e));
    CHECK_FALSE (s.push (e));
    s.clearPending();
    CHECK (s.pendingCount() == 0);
    CHECK (s.push (e));
}
