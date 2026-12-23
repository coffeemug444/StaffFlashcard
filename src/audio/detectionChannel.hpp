#pragma once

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
   };

   // Main thread.
   void setTarget(std::vector<NoteOctave> notes);
   std::vector<std::vector<NoteOctave>> takeDetections();

   // Audio thread.
   Target target() const;
   void addDetection(std::uint64_t generation, std::vector<NoteOctave> notes);

private:
   mutable std::mutex m_mutex;
   Target m_target;
   std::vector<std::vector<NoteOctave>> m_detections;
};
