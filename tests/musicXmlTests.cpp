#include "music/musicXml.hpp"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace
{

using Steps = std::vector<std::vector<NoteOctave>>;

std::string note(std::string_view pitch, std::string_view extra = "", int duration = 1)
{
   std::string out = "<note>";
   out += extra;
   if (pitch.empty())
   {
      out += "<rest/>";
   }
   else
   {
      out += "<pitch><step>" + std::string{pitch.substr(0, 1)} + "</step>";
      // "F#3", "Bb3" or "Fx3" for a double sharp.
      std::string_view rest = pitch.substr(1);
      if (rest.starts_with('#') or rest.starts_with('b') or rest.starts_with('x'))
      {
         const char sign = rest.front();
         out += std::string{"<alter>"} + (sign == '#' ? "1" : sign == 'b' ? "-1" : "2")
            + "</alter>";
         rest.remove_prefix(1);
      }
      out += "<octave>" + std::string{rest} + "</octave></pitch>";
   }
   out += "<duration>" + std::to_string(duration) + "</duration></note>";
   return out;
}

std::string score(std::string_view attributes, std::string_view bars)
{
   return R"(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE score-partwise PUBLIC "-//Recordare//DTD MusicXML 4.0 Partwise//EN"
   "http://www.musicxml.org/dtds/partwise.dtd">
<!-- exported -->
<score-partwise version="4.0">
 <work><work-title>Study &amp; Variation</work-title></work>
 <part-list><score-part id="P1"><part-name>Guitar</part-name></score-part></part-list>
 <part id="P1">
  <measure number="1"><attributes><divisions>1</divisions>)"
      + std::string{attributes} + "</attributes>" + std::string{bars}
      + "</measure></part></score-partwise>";
}

// A treble clef marked an octave lower: the pitches are the sounding ones.
constexpr std::string_view GUITAR_CLEF =
   "<clef><sign>G</sign><line>2</line><clef-octave-change>-1</clef-octave-change></clef>";

Steps stepsOf(const std::string& text)
{
   const auto piece = readMusicXml(text);
   REQUIRE_MESSAGE(piece.has_value(), piece.error());
   return piece->steps;
}

} // namespace

TEST_CASE("a melody is read in order, with its title and key")
{
   const auto piece = readMusicXml(score(
      std::string{"<key><fifths>2</fifths></key>"} + std::string{GUITAR_CLEF},
      note("E2") + note("F#3") + note("")
         + note("Bb3") + note("C#4")));
   REQUIRE(piece.has_value());
   CHECK(piece->title == "Study & Variation");
   CHECK(piece->key_signature.accidental == NoteModifier::SHARP);
   CHECK(piece->key_signature.positions.size() == 2);
   CHECK(piece->steps
         == Steps{{{Note::E, 0}}, {{Note::Fs, 1}}, {{Note::Bb, 1}}, {{Note::Cs, 1}}});
}

TEST_CASE("pitches without an octave mark are taken as written for guitar")
{
   // An octave above where it sounds, as scanned sheet music gives it.
   const std::string notes = note("E3") + note("C5");
   const Steps expected{{{Note::E, 0}}, {{Note::C, 1}}};
   CHECK(stepsOf(score("<clef><sign>G</sign><line>2</line></clef>", notes)) == expected);
   CHECK(stepsOf(score(
            "<transpose><diatonic>0</diatonic><chromatic>0</chromatic>"
            "<octave-change>-1</octave-change></transpose>",
            notes))
         == expected);
   // Sounding pitches under a marked clef.
   CHECK(stepsOf(score(GUITAR_CLEF, note("E2") + note("C4"))) == expected);
}

TEST_CASE("the octave is corrected if the notes do not fit otherwise")
{
   // Sounding pitches, but nothing says so.
   CHECK(stepsOf(score("", note("E2") + note("A2"))) == Steps{{{Note::E, 0}}, {{Note::A, 0}}});
   const auto too_wide = readMusicXml(score("", note("E2") + note("E7")));
   REQUIRE_FALSE(too_wide.has_value());
   CHECK(too_wide.error().contains("Bar 1"));
}

TEST_CASE("a few notes that do not fit are left out")
{
   // As in a scanned score with a misread note.
   std::string notes = note("G6");
   for (int i = 0; i < 20; ++i)
   {
      notes += note("A2") + note("B2");
   }
   const auto piece = readMusicXml(score(GUITAR_CLEF, notes));
   REQUIRE(piece.has_value());
   CHECK(piece->left_out == 1);
   CHECK(piece->steps.size() == 40);
   CHECK(piece->steps.front() == std::vector<NoteOctave>{{Note::A, 0}});
}

TEST_CASE("notes that start together form one step, across voices")
{
   const std::string chord = note("E2", "", 2) + note("B2", "<chord/>", 2);
   // A second voice starts with the chord and moves on a beat later.
   const std::string second_voice = "<backup><duration>2</duration></backup>"
      + note("G3") + note("A3");
   CHECK(stepsOf(score(GUITAR_CLEF, chord + second_voice))
         == Steps{{{Note::E, 0}, {Note::B, 0}, {Note::G, 1}}, {{Note::A, 1}}});
}

TEST_CASE("how the notes are written is kept for showing them")
{
   const std::string next_bar = "</measure><measure number=\"2\">";
   const std::string beamed = note(
      "E2", "<type>eighth</type><stem>down</stem><voice>2</voice><beam number=\"1\">begin</beam>");
   const std::string dotted = note("B2", "<type>quarter</type><dot/>");
   const auto piece = readMusicXml(score(GUITAR_CLEF, beamed + dotted + next_bar + dotted));
   REQUIRE(piece.has_value());
   CHECK(piece->bar_starts == std::vector<std::size_t>{0, 2});
   REQUIRE(piece->values.size() == 3);
   const NoteValue& first = piece->values.at(0).at(0);
   CHECK(first.halvings == 3);
   CHECK(first.stem_up == false);
   CHECK(first.voice == 2);
   CHECK(first.beam == NoteValue::Beam::BEGIN);
   CHECK(piece->values.at(1).at(0).halvings == 2);
   CHECK(piece->values.at(1).at(0).dots == 1);
   CHECK_FALSE(piece->values.at(1).at(0).stem_up.has_value());

   // Without types the notes are shown as whole notes.
   const auto plain = readMusicXml(score(GUITAR_CLEF, note("E2") + dotted));
   REQUIRE(plain.has_value());
   CHECK(plain->values.empty());
}

TEST_CASE("repeats are played out")
{
   const std::string next_bar = "</measure><measure number=\"2\">";
   const auto barline = [](std::string_view content) {
      return "<barline>" + std::string{content} + "</barline>";
   };
   const std::string forward = barline("<repeat direction=\"forward\"/>");
   const std::string backward = barline("<repeat direction=\"backward\"/>");
   const NoteOctave e{Note::E, 0};
   const NoteOctave b{Note::B, 0};
   const NoteOctave g{Note::G, 1};
   const NoteOctave a{Note::A, 1};

   // From the beginning, if nothing says from where.
   CHECK(stepsOf(score(GUITAR_CLEF, note("E2") + next_bar + note("B2") + backward))
         == Steps{{e}, {b}, {e}, {b}});
   // Each ending in its own pass.
   const std::string first = barline("<ending number=\"1\" type=\"start\"/>") + note("G3")
      + barline("<ending number=\"1\" type=\"stop\"/><repeat direction=\"backward\"/>");
   const std::string second = barline("<ending number=\"2\" type=\"start\"/>") + note("A3");
   const std::string third_bar = "</measure><measure number=\"3\">";
   const std::string fourth_bar = "</measure><measure number=\"4\">";
   CHECK(stepsOf(score(
            GUITAR_CLEF,
            note("E2") + next_bar + forward + note("B2") + third_bar + first + fourth_bar + second))
         == Steps{{e}, {b}, {g}, {b}, {a}});
   // A repeat that is never closed, as in scanned scores, goes to the end.
   CHECK(stepsOf(score(GUITAR_CLEF, note("E2") + next_bar + forward + note("B2")))
         == Steps{{e}, {b}, {b}});
}

TEST_CASE("ties, grace notes, unisons and other staves add nothing to play")
{
   const std::string bars =
      note("A2", "<tie type=\"start\"/>") + note("A2", "<tie type=\"stop\"/>")
      + "<note><grace/><pitch><step>D</step><octave>3</octave></pitch></note>"
      + note("B2") + note("B2", "<chord/>")
      + "<backup><duration>1</duration></backup>"
      + "<note><pitch><step>C</step><octave>3</octave></pitch><duration>1</duration>"
        "<staff>2</staff></note>";
   CHECK(stepsOf(score(GUITAR_CLEF, bars)) == Steps{{{Note::A, 0}}, {{Note::B, 0}}});
}

TEST_CASE("spellings are kept, and double accidentals respelled")
{
   CHECK(stepsOf(score(GUITAR_CLEF, note("B#3") + note("Cb4") + note("Fx3")))
         == Steps{{{Note::Bs, 1}}, {{Note::Cb, 1}}, {{Note::G, 1}}});
}

TEST_CASE("every key signature from seven flats to seven sharps exists")
{
   for (int fifths = -7; fifths <= 7; ++fifths)
   {
      const KeySignature key = keySignatureForFifths(fifths);
      CHECK(std::ssize(key.positions) == std::abs(fifths));
      if (fifths != 0)
      {
         CHECK(key.accidental == (fifths < 0 ? NoteModifier::FLAT : NoteModifier::SHARP));
      }
   }
}

TEST_CASE("files that cannot be played are explained")
{
   CHECK_FALSE(readMusicXml("").has_value());
   CHECK_FALSE(readMusicXml("PK\x03\x04 zipped").has_value());
   CHECK_FALSE(readMusicXml("<html><body>no</body></html>").has_value());
   CHECK_FALSE(readMusicXml("<score-partwise><part><measure>").has_value());
   CHECK_FALSE(readMusicXml("<score-partwise><part id='a'/></score-partwise>").has_value());
   CHECK_FALSE(readMusicXml(score("", note("") + note(""))).has_value());
   CHECK_FALSE(readMusicXml(std::string(100000, '<')).has_value());
   std::string deep;
   for (int i = 0; i < 100000; ++i)
   {
      deep += "<a>";
   }
   CHECK_FALSE(readMusicXml(deep).has_value());
}
