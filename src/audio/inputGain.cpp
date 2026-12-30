#include "inputGain.hpp"

#include "audio/noteDetector.hpp"

#include <algorithm>
#include <cmath>

namespace
{

constexpr double FULL_SCALE = 32768.0;
constexpr double MAX_GAIN = 100.0;
// The loudest playing is brought up to this peak, and never beyond it.
constexpr double PLAYING_PEAK = 0.25;
// The background noise stays below this level, which the detector still takes
// for silence.
constexpr double NOISE_LEVEL = 0.0006;
// How fast what was heard is forgotten, in decibels per second. A knock against
// the microphone, far louder than the playing, must not make it deaf for long,
// and playing on without a pause must not pass for noise.
constexpr double LOUDEST_FALL = 6.0;
constexpr double NOISE_RISE = 0.2;

double fromDecibels(double decibels)
{
   return std::pow(10.0, decibels / 20.0);
}

} // namespace

std::vector<std::int16_t> InputGain::amplify(std::span<const float> samples)
{
   if (samples.empty())
   {
      return {};
   }
   double peak = 0.0;
   double sum = 0.0;
   for (const float sample : samples)
   {
      const double value = sample;
      peak = std::max(peak, std::abs(value));
      sum += value * value;
   }
   const double level = std::sqrt(sum / static_cast<double>(samples.size()));
   const double seconds = static_cast<double>(samples.size())
      / static_cast<double>(NoteDetector::SAMPLE_RATE);
   m_loudest = std::max(peak, m_loudest * fromDecibels(-LOUDEST_FALL * seconds));
   // Inputs may be all zero until they have started, which says nothing about
   // their noise. If the first sound is a note already, that is taken for noise
   // until it stops: missing it is better than taking noise for notes.
   if (level > 0.0)
   {
      m_noise = m_noise > 0.0
         ? std::min(level, m_noise * fromDecibels(NOISE_RISE * seconds))
         : level;
   }

   const double before = m_gain;
   m_gain = MAX_GAIN;
   if (m_loudest > 0.0)
   {
      m_gain = std::min({m_gain, PLAYING_PEAK / m_loudest, NOISE_LEVEL / m_noise});
   }
   m_gain = std::max(m_gain, 1.0);

   // Going over to the new gain within the samples avoids a click.
   std::vector<std::int16_t> amplified;
   amplified.reserve(samples.size());
   for (std::size_t i = 0; i < samples.size(); ++i)
   {
      const double part = static_cast<double>(i + 1) / static_cast<double>(samples.size());
      const double value = samples[i] * std::lerp(before, m_gain, part) * FULL_SCALE;
      amplified.push_back(static_cast<std::int16_t>(
         std::lround(std::clamp(value, -FULL_SCALE, FULL_SCALE - 1.0))));
   }
   return amplified;
}
