#pragma once

#include "game/exercise.hpp"
#include "music/fretboard.hpp"
#include "music/intervals.hpp"
#include "music/scales.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>

// The values are stored in the saved selection file.
enum class PracticeMode : std::uint8_t
{
   SCALES = 0,
   POSITIONS = 1,
   STRINGS = 2,
   CHORDS = 3,
   FREEPLAY = 4,
   INTERVALS = 5,
   PIECE = 6
};
inline constexpr std::size_t PRACTICE_MODE_COUNT = 7;

struct ScaleSpec
{
   Key key;
   std::string_view label;
   std::string_view name;
};

// Saved selections store indices into this, so only append to it.
inline constexpr std::array<ScaleSpec, 11> SCALES = {{
   {Key::MAJOR, "Major", "major"},
   {Key::MINOR, "Minor", "minor"},
   {Key::MAJOR_PENTATONIC, "Major Pentatonic", "major pentatonic"},
   {Key::MINOR_PENTATONIC, "Minor Pentatonic", "minor pentatonic"},
   {Key::HARMONIC_MINOR, "Harmonic Minor", "harmonic minor"},
   {Key::MELODIC_MINOR, "Melodic Minor", "melodic minor"},
   {Key::DORIAN, "Dorian", "Dorian"},
   {Key::PHRYGIAN, "Phrygian", "Phrygian"},
   {Key::LYDIAN, "Lydian", "Lydian"},
   {Key::MIXOLYDIAN, "Mixolydian", "Mixolydian"},
   {Key::LOCRIAN, "Locrian", "Locrian"},
}};

// Everything chosen on the setup screen. Choices of inactive modes are kept.
struct PracticeSelection
{
   PracticeMode mode{PracticeMode::SCALES};

   // Scales and freeplay. Indices into ROOT_NOTES and SCALES.
   std::optional<std::size_t> root;
   std::optional<std::size_t> scale;

   std::array<bool, FRET_POSITION_NAMES.size()> positions{};
   std::array<bool, STRING_COUNT> strings{};
   // Apply to positions and strings.
   bool sharps{false};
   bool flats{false};

   std::array<bool, 9> chord_qualities{}; // ordered like allChordQualities()
   std::array<bool, FRET_POSITION_NAMES.size()> chord_positions{};
   bool top_three_strings{false};

   std::array<bool, INTERVALS.size()> intervals{};
   std::array<bool, FRET_POSITION_NAMES.size()> interval_positions{};

   // The file name of the piece to play; empty if none is chosen.
   std::string piece;

   bool operator==(const PracticeSelection&) const = default;
};

// Whether the chord quality has few enough notes for the selected strings.
bool isQualityAvailable(const PracticeSelection& selection, std::size_t quality);
// Deselects chord qualities that are not available.
void removeUnavailableQualities(PracticeSelection& selection);

// How many sets the active mode has selected; 0 means it cannot be started.
int selectionCount(const PracticeSelection& selection);
// Returns nullopt if the selection is incomplete, and for a piece, which has to
// be read from its file instead.
std::optional<Exercise> buildExercise(const PracticeSelection& selection);

// Names the exercise, to keep its best score. Empty if it is incomplete.
std::string describeExercise(const PracticeSelection& selection);

// Unknown or invalid entries are ignored.
PracticeSelection readSelection(std::istream& in);
void writeSelection(std::ostream& out, const PracticeSelection& selection);
