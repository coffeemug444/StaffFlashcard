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
#include <span>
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
   INTERVALS = 5, // no longer offered: intervals are an option of STRINGS, and
                  // files that name this mode are read as that one
   PIECE = 6
};
inline constexpr std::size_t PRACTICE_MODE_COUNT = 7;

// The exercises are offered in two groups: drills ask for random notes or
// chords, and the others are played freely or from start to end.
enum class PracticeSection : std::uint8_t
{
   DRILL = 0,
   PLAY = 1
};
inline constexpr std::size_t PRACTICE_SECTION_COUNT = 2;

PracticeSection sectionOf(PracticeMode mode);
// The modes of a section, in the order they are offered.
std::span<const PracticeMode> modesIn(PracticeSection section);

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

// The first scales of SCALES and the first chord qualities of
// allChordQualities() are always offered, the others only in advanced mode.
inline constexpr std::size_t BASIC_SCALE_COUNT = 4;
inline constexpr std::size_t BASIC_CHORD_QUALITY_COUNT = 2;

// Everything chosen on the setup screen. Choices of inactive modes are kept.
struct PracticeSelection
{
   PracticeMode mode{PracticeMode::SCALES};
   // The mode last used in each section, indexed by PracticeSection. Change
   // the mode with setMode() to keep this up to date.
   std::array<PracticeMode, PRACTICE_SECTION_COUNT> last_modes{
      PracticeMode::SCALES, PracticeMode::PIECE};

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

   // For strings: with any of these chosen, each note is asked for together
   // with a note that far above it on the next string, instead of alone.
   std::array<bool, INTERVALS.size()> intervals{};

   // The file name of the piece to play; empty if none is chosen.
   std::string piece;

   bool operator==(const PracticeSelection&) const = default;
};

void setMode(PracticeSelection& selection, PracticeMode mode);

// Whether the chord quality has few enough notes for the selected strings.
bool isQualityAvailable(const PracticeSelection& selection, std::size_t quality);

// Whether the strings are practised with a second note, see `intervals`.
bool hasIntervals(const PracticeSelection& selection);
// Whether the interval can be played from any of the chosen strings. Only the
// minor 2nd may not: it fits on the G string, and on the A, D and B strings
// only from one root that needs sharps or flats to be included.
bool isIntervalAvailable(const PracticeSelection& selection, std::size_t interval);
// Whether the string can be asked from: the high e string cannot while an
// interval is chosen, because there is no string above it.
bool isStringAvailable(const PracticeSelection& selection, std::size_t string);

// Deselects the chord qualities, intervals and strings that are not available.
void removeUnavailableChoices(PracticeSelection& selection);

// Deselects the scale and the chord qualities that are only offered in
// advanced mode.
void removeAdvancedChoices(PracticeSelection& selection);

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
