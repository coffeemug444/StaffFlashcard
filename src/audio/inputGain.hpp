#pragma once

#include <cstdint>
#include <span>
#include <vector>

// Makes a quiet input as loud as the detector needs it, which takes everything
// below a fixed level for silence. The microphone of a phone is far quieter
// than an audio interface when nothing amplifies it. A loud input is left as it
// is.
//
// The gain follows the loudest playing and the background noise lately. It only
// grows slowly, so that a note still fades.
class InputGain
{
public:
   // Amplifies the next samples, which are between -1 and 1.
   std::vector<std::int16_t> amplify(std::span<const float> samples);

   // How much the last samples were amplified, at least 1.
   double gain() const { return m_gain; }

   // Forgets the input.
   void reset() { *this = {}; }

private:
   double m_loudest{0.0}; // peak
   double m_noise{0.0}; // level, or 0 before anything was heard
   double m_gain{1.0};
};
