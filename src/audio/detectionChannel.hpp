#pragma once

#include "audio/pitch.hpp"
#include "music/note.hpp"

#include <cstdint>
#include <mutex>
#include <vector>

// The only state shared between the audio thread and the main thread. The main
// thread publishes the notes to listen for; the audio thread sends back what
// it heard. Detections made for an earlier target are dropped.
class DetectionChannel
{
public:
   struct Target
   {
      std::vector<NoteOctave> notes;
      std::uint64_t generation{0};
      bool tuning{false}; // measure the pitch instead of recognising notes
      // Report the notes that are struck, whichever they are, instead of
      // checking the notes above: for following a piece.
      bool follow{false};
   };

   // Main thread.
   void setTarget(std::vector<NoteOctave> notes);
   // Listens for notes being struck, to follow a piece. This is one target
   // for the whole piece: what was struck is reported whatever step it is on.
   void follow();

   // What one window held: the notes that were detected or, while following,
   // struck, and with those the notes that only got louder.
   struct Detection
   {
      std::vector<NoteOctave> notes;
      std::vector<NoteOctave> louder;
   };
   std::vector<Detection> takeDetections();
   // Whether a note was struck since the target was set or this was last
   // called.
   bool takeAttack();
   void setTuning(bool tuning);
   // The latest measurement while tuning.
   PitchReading pitch() const;

   // Audio thread.
   Target target() const;
   void addDetection(
      std::uint64_t generation, std::vector<NoteOctave> notes, std::vector<NoteOctave> louder = {});
   void addAttack(std::uint64_t generation);
   void setPitch(const PitchReading& reading);

private:
   mutable std::mutex m_mutex;
   Target m_target;
   std::vector<Detection> m_detections;
   bool m_attack{false};
   PitchReading m_pitch;
};
