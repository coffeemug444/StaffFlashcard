#pragma once

#include "music/types.hpp"

#include <SFML/Audio.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

class AudioProcessor : public sf::SoundRecorder
{
public:
   using NotesCallback = std::function<void(const std::vector<NoteOctave>&)>;
   using TargetProvider = std::function<std::vector<NoteOctave>()>;

   AudioProcessor(NotesCallback on_notes_detected, TargetProvider target_provider);
   ~AudioProcessor() override;

   bool onProcessSamples(const int16_t* samples, std::size_t sample_count) override;

private:
   NotesCallback m_on_notes_detected;
   TargetProvider m_target_provider;
   std::vector<int16_t> m_buffer;
   std::vector<double> m_samples;
   std::size_t m_pending_samples = 0;

   std::vector<NoteOctave> m_pending_chord;
   int m_pending_chord_frames{0};
};
