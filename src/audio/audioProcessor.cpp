#include "audioProcessor.hpp"

#include "audio/pitch.hpp"

#include <iterator>
#include <utility>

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
   if (target.tuning)
   {
      m_channel.setPitch(measurePitch(m_buffer));
      return true;
   }
   std::vector<NoteOctave> detected = m_detector.analyse(m_buffer, target.notes);
   if (not detected.empty())
   {
      m_channel.addDetection(target.generation, std::move(detected));
   }
   return true;
}
