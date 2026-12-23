#pragma once

#include "audio/attackDetector.hpp"
#include "audio/detectionChannel.hpp"
#include "audio/noteDetector.hpp"

#include <SFML/Audio.hpp>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <span>
#include <vector>

// Records from the selected device, runs the detector or the tuner's pitch
// measurement on a sliding window, and sends the results through the channel, which must outlive this object.
class AudioProcessor : public sf::SoundRecorder
{
public:
   explicit AudioProcessor(DetectionChannel& channel);
   ~AudioProcessor() override;

private:
   // onStart runs before recording begins; onProcessSamples on the audio thread.
   bool onStart() override;
   bool onProcessSamples(const std::int16_t* samples, std::size_t sample_count) override;
   void analyse(std::span<const std::int16_t> window);

   DetectionChannel& m_channel;
   NoteDetector m_detector;
   AttackDetector m_attack_detector;
   std::vector<std::int16_t> m_buffer;
   std::size_t m_pending_samples{0}; // not yet at the end of a window
   std::ofstream m_recording;
};
