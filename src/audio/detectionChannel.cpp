#include "detectionChannel.hpp"

#include <utility>

void DetectionChannel::setTarget(std::vector<NoteOctave> notes)
{
   const std::scoped_lock lock{m_mutex};
   m_target.notes = std::move(notes);
   m_target.follow = false;
   ++m_target.generation;
   m_detections.clear();
   m_attack = false;
}

void DetectionChannel::follow()
{
   const std::scoped_lock lock{m_mutex};
   if (m_target.follow)
   {
      return;
   }
   m_target.notes.clear();
   m_target.follow = true;
   ++m_target.generation;
   m_detections.clear();
   m_attack = false;
}

bool DetectionChannel::takeAttack()
{
   const std::scoped_lock lock{m_mutex};
   return std::exchange(m_attack, false);
}

void DetectionChannel::addAttack(std::uint64_t generation)
{
   const std::scoped_lock lock{m_mutex};
   if (generation == m_target.generation)
   {
      m_attack = true;
   }
}

std::vector<DetectionChannel::Detection> DetectionChannel::takeDetections()
{
   const std::scoped_lock lock{m_mutex};
   return std::exchange(m_detections, {});
}

DetectionChannel::Target DetectionChannel::target() const
{
   const std::scoped_lock lock{m_mutex};
   return m_target;
}

void DetectionChannel::addDetection(
   std::uint64_t generation, std::vector<NoteOctave> notes, std::vector<NoteOctave> louder)
{
   const std::scoped_lock lock{m_mutex};
   if (generation == m_target.generation)
   {
      m_detections.push_back({.notes = std::move(notes), .louder = std::move(louder)});
   }
}

void DetectionChannel::setTuning(bool tuning)
{
   const std::scoped_lock lock{m_mutex};
   m_target.tuning = tuning;
   m_pitch = {};
}

PitchReading DetectionChannel::pitch() const
{
   const std::scoped_lock lock{m_mutex};
   return m_pitch;
}

void DetectionChannel::setPitch(const PitchReading& reading)
{
   const std::scoped_lock lock{m_mutex};
   m_pitch = reading;
}
