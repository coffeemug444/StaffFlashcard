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
   explicit AudioProcessor(std::function<void(NoteOctave)> on_note_guessed);
   ~AudioProcessor() override;

   bool onProcessSamples(const int16_t* samples, std::size_t sample_count) override;

private:
   std::function<void(NoteOctave)> m_on_note_guessed;
   std::vector<int16_t> m_buffer;
   std::vector<double> m_samples;
   std::size_t m_pending_samples = 0;
};
