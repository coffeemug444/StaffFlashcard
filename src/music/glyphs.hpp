#pragma once

#include <cuchar>

// Unicode musical symbols rendered by resource/font.ttf.
namespace glyphs
{

inline constexpr char32_t FLAT = U'\U0000266D';
inline constexpr char32_t NATURAL = U'\U0000266E';
inline constexpr char32_t SHARP = U'\U0000266F';
inline constexpr char32_t WHOLE_NOTE = U'\U0001D15D';
inline constexpr char32_t CLEF = U'\U0001D11E';
inline constexpr char32_t STAFF = U'\U0001D11A';
inline constexpr char32_t STAFF_SINGLE = U'\U0001D116';
inline constexpr char32_t STAFF_DOUBLE = U'\U0001D117';
inline constexpr char32_t STAFF_TRIPLE = U'\U0001D118';

} // namespace glyphs
