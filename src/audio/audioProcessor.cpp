#include "audioProcessor.hpp"

#include <iterator>

namespace
{

constexpr std::size_t WINDOW_SAMPLES = NoteDetector::WINDOW_SAMPLES;
constexpr std::size_t HOP_SAMPLES = NoteDetector::SAMPLE_RATE / 20; // 50 ms

} // namespace

AudioProcessor::AudioProcessor(DetectionChannel& channel)
   : m_channel{channel}
{
   m_buffer.reserve(WINDOW_SAMPLES + HOP_SAMPLES);
}

AudioProcessor::~AudioProcessor()
{
   stop();
}

bool AudioProcessor::onStart()
{
   m_buffer.clear();
   m_pending_samples = 0;
   m_detector.reset();
   return true;
}

void AudioProcessor::onStop()
{
   m_channel.clearLatest();
}

bool AudioProcessor::onProcessSamples(const std::int16_t* samples, std::size_t sample_count)
{
   m_buffer.insert(m_buffer.end(), samples, std::next(samples, sample_count));
   m_pending_samples += sample_count;

   if (m_buffer.size() < WINDOW_SAMPLES or m_pending_samples < HOP_SAMPLES)
   {
      return true;
   }
   m_pending_samples %= HOP_SAMPLES;

   const auto excess = static_cast<std::ptrdiff_t>(m_buffer.size() - WINDOW_SAMPLES);
   m_buffer.erase(m_buffer.begin(), std::next(m_buffer.begin(), excess));

   const DetectionChannel::Target target = m_channel.target();
   m_channel.addDetection(target.generation, m_detector.analyse(m_buffer, target.notes));
   return true;
}
