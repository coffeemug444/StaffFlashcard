#pragma once

#include "audio/noteDetector.hpp"

#include <SFML/Audio.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

// Records from the selected device and runs the detector on a sliding window.
// Both callbacks are invoked from the audio thread.
class AudioProcessor : public sf::SoundRecorder
{
public:
   using NotesCallback = std::function<void(const std::vector<NoteOctave>&)>;
   using TargetProvider = std::function<std::vector<NoteOctave>()>;

   AudioProcessor(NotesCallback on_notes_detected, TargetProvider target_provider);
   ~AudioProcessor() override;

private:
   bool onStart() override;
   bool onProcessSamples(const std::int16_t* samples, std::size_t sample_count) override;

   NotesCallback m_on_notes_detected;
   TargetProvider m_target_provider;
   NoteDetector m_detector;
   std::vector<std::int16_t> m_buffer;
   std::size_t m_pending_samples = 0;
};
