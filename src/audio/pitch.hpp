#pragma once

#include <cstdint>
#include <optional>
#include <span>

// Pitch measurement for the tuner. Unlike NoteDetector, it works however far
// a string is out of tune, but only for one string at a time.

struct PitchReading
{
   // In hertz; empty if no clear pitch was heard.
   std::optional<float> frequency{};
   // Perceived loudness from 0 to 1.
   float level{0.f};
};

// Uses the end of a window of NoteDetector::WINDOW_SAMPLES samples.
PitchReading measurePitch(std::span<const std::int16_t> window);

struct StringTuning
{
   int string;
   float cents; // positive if it is sharp
};

// A string that is no further off than this is in tune.
inline constexpr float IN_TUNE_CENTS = 5.f;

// The open string whose pitch is closest to the frequency.
StringTuning closestString(float frequency);
