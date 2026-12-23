#pragma once

#include "audio/detectionChannel.hpp"
#include "audio/noteDetector.hpp"

#include <SFML/Audio.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

// Records from the selected device, runs the detector on a sliding window, and
// sends the results through the channel, which must outlive this object.
class AudioProcessor : public sf::SoundRecorder
{
public:
   explicit AudioProcessor(DetectionChannel& channel);
   ~AudioProcessor() override;

private:
   // onStart and onStop run while not recording; onProcessSamples on the audio
   // thread.
   bool onStart() override;
   void onStop() override;
   bool onProcessSamples(const std::int16_t* samples, std::size_t sample_count) override;

   DetectionChannel& m_channel;
   NoteDetector m_detector;
   std::vector<std::int16_t> m_buffer;
   std::size_t m_pending_samples{0};
};
