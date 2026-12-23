#pragma once

#include "music/note.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// Recognises notes in fixed-size windows of mono audio. Knows nothing about
// where the audio comes from, so it can be tested with synthesised samples.
class NoteDetector
{
public:
   static constexpr std::size_t SAMPLE_RATE = 44100;
   static constexpr std::size_t WINDOW_SAMPLES = SAMPLE_RATE / 4; // 250 ms

   NoteDetector();

   // Analyses one window of WINDOW_SAMPLES samples and returns the recognised
   // notes, or nothing if there is no clear result. With several target notes
   // the window is checked against that chord, and is only reported once it
   // has been stable for a few windows; otherwise the best single note wins.
   std::vector<NoteOctave> analyse(
      std::span<const std::int16_t> window,
      std::span<const NoteOctave> target);

   // For following a piece: analyses one window, and returns the notes that
   // were struck just now, each one once. Call it for consecutive windows.
   //
   // A struck note gets louder by a good part of what gets louder at all,
   // stands out from the semitones beside it, and is not a harmonic of a lower
   // note that got louder with it. Notes that ring on are not returned, and
   // neither is anything in the first few windows.
   std::vector<NoteOctave> struckNotes(std::span<const std::int16_t> window);
   // The notes that got louder than they were lately in the window that
   // struckNotes() saw last, whether they look struck or not: a second note
   // that is played with another one often shows no more than this.
   const std::vector<NoteOctave>& louderNotes() const { return m_louder; }

   // Forgets what earlier windows contained.
   void reset();

private:
   std::vector<NoteOctave> stabiliseChord(std::vector<NoteOctave> detected);

   std::vector<double> m_windowed_samples;
   std::vector<NoteOctave> m_pending_chord;
   int m_pending_chord_frames{0};

   // For struckNotes(): the level of every semitone in the latest windows,
   // oldest first, and the stroke that each semitone may be in.
   struct Stroke
   {
      int age{0}; // in windows, from 1; 0 if there is none
      int seen{0}; // windows in a row in which it looked like a struck note
      bool reported{false};
      bool grew{false}; // in the window before
   };
   std::vector<std::vector<double>> m_recent_levels;
   std::vector<Stroke> m_strokes;
   std::vector<NoteOctave> m_louder;
   // The highest level of every semitone lately, falling slowly.
   std::vector<double> m_peaks;
};
