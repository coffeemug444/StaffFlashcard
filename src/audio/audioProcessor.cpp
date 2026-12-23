#include "audioProcessor.hpp"

#include "audio/pitch.hpp"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <span>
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
   // For working on the detection: keeps what was heard, as 16-bit mono
   // samples without a header.
   if (const char* path = std::getenv("STAFF_RECORD"))
   {
      m_recording.open(path, std::ios::binary);
   }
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
   m_attack_detector.reset();
   return true;
}

bool AudioProcessor::onProcessSamples(const std::int16_t* samples, std::size_t sample_count)
{
   if (m_recording.is_open())
   {
      m_recording.write(
         reinterpret_cast<const char*>(samples),
         static_cast<std::streamsize>(sample_count * sizeof(std::int16_t)));
   }
   m_buffer.insert(m_buffer.end(), samples, std::next(samples, sample_count));
   m_pending_samples += sample_count;

   // One window for every 50 ms, however many samples arrive at once: the
   // detector counts windows.
   while (m_pending_samples >= HOP_SAMPLES)
   {
      m_pending_samples -= HOP_SAMPLES;
      const std::size_t end = m_buffer.size() - m_pending_samples;
      if (end >= WINDOW_SAMPLES)
      {
         analyse(std::span{m_buffer}.subspan(end - WINDOW_SAMPLES, WINDOW_SAMPLES));
      }
   }
   const std::size_t kept = WINDOW_SAMPLES + m_pending_samples;
   if (m_buffer.size() > kept)
   {
      m_buffer.erase(
         m_buffer.begin(),
         std::next(m_buffer.begin(), static_cast<std::ptrdiff_t>(m_buffer.size() - kept)));
   }
   return true;
}

void AudioProcessor::analyse(std::span<const std::int16_t> window)
{
   const DetectionChannel::Target target = m_channel.target();
   if (target.tuning)
   {
      m_channel.setPitch(measurePitch(window));
      return;
   }
   if (target.follow)
   {
      std::vector<NoteOctave> struck = m_detector.struckNotes(window);
      if (not struck.empty() or not m_detector.louderNotes().empty())
      {
         m_channel.addDetection(target.generation, std::move(struck), m_detector.louderNotes());
      }
      return;
   }
   if (m_attack_detector.update(window.last(HOP_SAMPLES)))
   {
      m_channel.addAttack(target.generation);
   }
   std::vector<NoteOctave> detected = m_detector.analyse(window, target.notes);
   if (not detected.empty())
   {
      m_channel.addDetection(target.generation, std::move(detected));
   }
}
