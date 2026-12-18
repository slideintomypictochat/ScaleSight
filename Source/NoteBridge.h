#pragma once
#include <array>
#include <atomic>
#include <cstdint>

/*  Lock-free hand-over of note data from the audio thread to the window.

    The audio thread (processBlock) is the only writer. The window reads on a ~30 Hz timer.
    Everything here is a plain atomic: no locks, no allocation, safe to call from processBlock.

      held[n]          true while MIDI note n sounds (key down, or released while the sustain pedal is down)
      velocity[n]      how hard note n was last played (1..127)
      noteOnCount[pc]  counts every note-on per pitch class (C..B). It only ever goes up, so the
                       window can see notes that started and ended between two of its frames
                       by comparing with the count it saw last time.
      sustain          true while the sustain pedal is down
      version          bumped on every change, so the window can skip frames where nothing happened
*/
struct NoteBridge
{
    static_assert (std::atomic<bool>::is_always_lock_free);
    static_assert (std::atomic<std::uint32_t>::is_always_lock_free);

    std::array<std::atomic<bool>, 128> held {};
    std::array<std::atomic<std::uint8_t>, 128> velocity {};
    std::array<std::atomic<std::uint32_t>, 12> noteOnCount {};
    std::atomic<bool> sustain { false };
    std::atomic<std::uint32_t> version { 0 };

    void noteOn (int note, int vel = 100) noexcept
    {
        if (note < 0 || note > 127)
            return;

        velocity[(size_t) note].store ((std::uint8_t) (vel < 1 ? 1 : vel > 127 ? 127 : vel), std::memory_order_relaxed);
        held[(size_t) note].store (true, std::memory_order_relaxed);
        noteOnCount[(size_t) (note % 12)].fetch_add (1, std::memory_order_relaxed);
        version.fetch_add (1, std::memory_order_release);
    }

    void noteOff (int note) noexcept
    {
        if (note < 0 || note > 127)
            return;

        if (held[(size_t) note].exchange (false, std::memory_order_relaxed))
            version.fetch_add (1, std::memory_order_release);
    }

    void setSustain (bool isDown) noexcept
    {
        if (sustain.exchange (isDown, std::memory_order_relaxed) != isDown)
            version.fetch_add (1, std::memory_order_release);
    }

    void allNotesOff() noexcept
    {
        bool changed = false;
        for (auto& h : held)
            changed |= h.exchange (false, std::memory_order_relaxed);

        if (changed)
            version.fetch_add (1, std::memory_order_release);
    }
};
