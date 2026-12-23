#include "detectionChannel.hpp"

#include <utility>

void DetectionChannel::setTarget(std::vector<NoteOctave> notes)
{
   const std::scoped_lock lock{m_mutex};
   m_target.notes = std::move(notes);
   ++m_target.generation;
   m_detections.clear();
}

std::vector<std::vector<NoteOctave>> DetectionChannel::takeDetections()
{
   const std::scoped_lock lock{m_mutex};
   return std::exchange(m_detections, {});
}

DetectionChannel::Target DetectionChannel::target() const
{
   const std::scoped_lock lock{m_mutex};
   return m_target;
}

Detection DetectionChannel::latest() const
{
   const std::scoped_lock lock{m_mutex};
   return m_latest;
}

void DetectionChannel::clearLatest()
{
   const std::scoped_lock lock{m_mutex};
   m_latest = {};
}

void DetectionChannel::addDetection(std::uint64_t generation, Detection detection)
{
   const std::scoped_lock lock{m_mutex};
   if (generation == m_target.generation and not detection.notes.empty())
   {
      m_detections.push_back(detection.notes);
   }
   m_latest = std::move(detection);
}
