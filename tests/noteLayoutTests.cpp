#include "music/noteLayout.hpp"

#include <doctest/doctest.h>

#include <vector>

namespace
{

SpelledNote sharp(Note note, int octave)
{
   return {.note = {note, octave}, .accidental = NoteModifier::SHARP};
}

} // namespace

TEST_CASE("the upper note of a second is moved aside")
{
   using Notes = std::vector<NoteOctave>;
   using Aside = std::vector<bool>;
   // E, G and B leave room for each other.
   CHECK(headsMovedAside(Notes{{Note::E, 1}, {Note::G, 1}, {Note::B, 1}}) == Aside{false, false, false});
   CHECK(headsMovedAside(Notes{{Note::G, 1}, {Note::A, 1}}) == Aside{false, true});
   // Whatever the order, and only every other one of a cluster.
   CHECK(headsMovedAside(Notes{{Note::A, 1}, {Note::B, 1}, {Note::G, 1}}) == Aside{true, false, false});
   CHECK(headsMovedAside(Notes{}).empty());
}

TEST_CASE("accidentals that are close together get columns of their own")
{
   // A third apart they would overlap: the highest stays beside its note.
   const std::vector<SpelledNote> close = {sharp(Note::Gs, 1), sharp(Note::Bs, 1)};
   CHECK(accidentalColumns(close) == std::vector{1, 0});
   // An octave apart they do not, and a note without one needs no column.
   const std::vector<SpelledNote> wide = {
      sharp(Note::Gs, 1), {.note = {Note::B, 1}, .accidental = {}}, sharp(Note::Gs, 2)};
   CHECK(accidentalColumns(wide) == std::vector{0, 0, 0});
}
