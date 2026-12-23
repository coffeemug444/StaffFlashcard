#pragma once

#include "music/note.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

struct Detection
{
   // What to compare with the target; empty if there is no clear result.
   std::vector<NoteOctave> notes{};
   // The only note that is sounding, whatever the target is.
   std::optional<NoteOctave> lone_note{};
   // How far the best single note is from equal temperament.
   float cents{0.f};
   // Perceived loudness from 0 to 1.
   float level{0.f};
};

// Recognises notes in fixed-size windows of mono audio. Knows nothing about
// where the audio comes from, so it can be tested with synthesised samples.
class NoteDetector
{
public:
   static constexpr std::size_t SAMPLE_RATE = 44100;
   static constexpr std::size_t WINDOW_SAMPLES = SAMPLE_RATE / 4; // 250 ms

   NoteDetector();

   // Analyses one window of WINDOW_SAMPLES samples. With several target notes
   // the window is checked against that chord, and is only reported once it
   // has been stable for a few windows; otherwise the best single note wins.
   Detection analyse(
      std::span<const std::int16_t> window,
      std::span<const NoteOctave> target);

   // Forgets what earlier windows contained.
   void reset();

private:
   std::vector<NoteOctave> stabiliseChord(std::vector<NoteOctave> detected);

   std::vector<double> m_windowed_samples;
   std::vector<NoteOctave> m_pending_chord;
   int m_pending_chord_frames{0};
};
