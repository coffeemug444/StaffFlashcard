#pragma once

#include <cstdint>
#include <optional>
#include <span>

// Pitch measurement for the tuner. Unlike NoteDetector, it works however far
// a string is out of tune, but only for one string at a time.

// The pitch in hertz, or nothing if no clear one was heard. Uses the end of a
// window of NoteDetector::WINDOW_SAMPLES samples.
std::optional<float> measurePitch(std::span<const std::int16_t> window);

struct StringTuning
{
   int string;
   float cents; // positive if it is sharp
};

// A string that is no further off than this is in tune.
inline constexpr float IN_TUNE_CENTS = 5.f;

// The open string whose pitch is closest to the frequency.
StringTuning closestString(float frequency);
