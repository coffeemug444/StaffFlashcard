#include "musicXml.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace
{

// A message for the player.
struct Unreadable
{
   std::string message;
};

// --- A small XML reader: elements, attributes and text are all that MusicXML
// needs. Namespaces, entities other than the predefined ones and validation
// are left out.

constexpr int MAX_DEPTH = 64;

struct Element
{
   std::string name;
   std::vector<std::pair<std::string, std::string>> attributes;
   std::string text;
   std::vector<Element> children;

   const Element* child(std::string_view child_name) const
   {
      const auto it = std::ranges::find(children, child_name, &Element::name);
      return it == children.end() ? nullptr : &*it;
   }

   std::string_view attribute(std::string_view attribute_name) const
   {
      for (const auto& [key, value] : attributes)
      {
         if (key == attribute_name)
         {
            return value;
         }
      }
      return {};
   }
};

bool isSpace(char c)
{
   return c == ' ' or c == '\t' or c == '\n' or c == '\r';
}

std::string_view trim(std::string_view text)
{
   while (not text.empty() and isSpace(text.front()))
   {
      text.remove_prefix(1);
   }
   while (not text.empty() and isSpace(text.back()))
   {
      text.remove_suffix(1);
   }
   return text;
}

void appendCodePoint(std::string& out, std::uint32_t code)
{
   if (code < 0x80)
   {
      out += static_cast<char>(code);
   }
   else if (code < 0x800)
   {
      out += static_cast<char>(0xC0 | (code >> 6));
      out += static_cast<char>(0x80 | (code & 0x3F));
   }
   else if (code < 0x10000)
   {
      out += static_cast<char>(0xE0 | (code >> 12));
      out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
      out += static_cast<char>(0x80 | (code & 0x3F));
   }
   else if (code < 0x110000)
   {
      out += static_cast<char>(0xF0 | (code >> 18));
      out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
      out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
      out += static_cast<char>(0x80 | (code & 0x3F));
   }
}

// Replaces the predefined entities and character references. Anything else
// that starts with an ampersand is kept as it is.
std::string decode(std::string_view text)
{
   constexpr std::array<std::pair<std::string_view, char>, 5> ENTITIES = {{
      {"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}}};

   std::string out;
   out.reserve(text.size());
   while (not text.empty())
   {
      const std::size_t ampersand = text.find('&');
      out += text.substr(0, ampersand);
      if (ampersand == std::string_view::npos)
      {
         break;
      }
      text.remove_prefix(ampersand);
      const std::size_t end = text.find(';');
      const std::string_view name =
         end == std::string_view::npos ? std::string_view{} : text.substr(1, end - 1);
      bool replaced = false;
      if (name.starts_with('#'))
      {
         const bool hex = name.starts_with("#x");
         const std::string_view digits = name.substr(hex ? 2 : 1);
         std::uint32_t code = 0;
         const auto result = std::from_chars(
            digits.data(), digits.data() + digits.size(), code, hex ? 16 : 10);
         if (result.ec == std::errc{} and result.ptr == digits.data() + digits.size())
         {
            appendCodePoint(out, code);
            replaced = true;
         }
      }
      else if (const auto it = std::ranges::find(ENTITIES, name, &std::pair<std::string_view, char>::first);
               it != ENTITIES.end())
      {
         out += it->second;
         replaced = true;
      }
      if (replaced)
      {
         text.remove_prefix(end + 1);
      }
      else
      {
         out += '&';
         text.remove_prefix(1);
      }
   }
   return out;
}

class XmlReader
{
public:
   explicit XmlReader(std::string_view text)
      : m_text{text}
   {
   }

   // The root element.
   Element read()
   {
      while (true)
      {
         m_position = m_text.find('<', m_position);
         if (m_position == std::string_view::npos)
         {
            fail();
         }
         if (not skipMarkup())
         {
            return readElement(0);
         }
      }
   }

private:
   [[noreturn]] static void fail()
   {
      throw Unreadable{"This is not a complete MusicXML file."};
   }

   bool startsWith(std::string_view prefix) const
   {
      return m_text.substr(m_position).starts_with(prefix);
   }

   void skipPast(std::string_view end)
   {
      const std::size_t found = m_text.find(end, m_position);
      if (found == std::string_view::npos)
      {
         fail();
      }
      m_position = found + end.size();
   }

   // Skips a comment, a processing instruction or a declaration that starts
   // here. Returns false if this is an element instead.
   bool skipMarkup()
   {
      if (startsWith("<!--"))
      {
         skipPast("-->");
      }
      else if (startsWith("<?"))
      {
         skipPast("?>");
      }
      else if (startsWith("<!"))
      {
         // A document type may contain declarations in square brackets.
         const std::size_t end = m_text.find_first_of("[>", m_position);
         if (end != std::string_view::npos and m_text[end] == '[')
         {
            m_position = end;
            skipPast("]");
         }
         skipPast(">");
      }
      else
      {
         return false;
      }
      return true;
   }

   char peek() const
   {
      if (m_position >= m_text.size())
      {
         fail();
      }
      return m_text[m_position];
   }

   void skipSpace()
   {
      while (isSpace(peek()))
      {
         ++m_position;
      }
   }

   std::string_view readUntil(std::string_view stops)
   {
      const std::size_t end = m_text.find_first_of(stops, m_position);
      if (end == std::string_view::npos)
      {
         fail();
      }
      const std::string_view out = m_text.substr(m_position, end - m_position);
      m_position = end;
      return out;
   }

   // Starts at the '<' of the opening tag.
   Element readElement(int depth)
   {
      if (depth > MAX_DEPTH)
      {
         fail();
      }
      ++m_position;
      Element element;
      element.name = readUntil(" \t\r\n/>");
      if (element.name.empty())
      {
         fail();
      }

      while (true)
      {
         skipSpace();
         if (startsWith("/>"))
         {
            m_position += 2;
            return element;
         }
         if (peek() == '>')
         {
            ++m_position;
            break;
         }
         std::string key{readUntil(" \t\r\n=/>")};
         skipSpace();
         if (key.empty() or peek() != '=')
         {
            fail();
         }
         ++m_position;
         skipSpace();
         const char quote = peek();
         if (quote != '"' and quote != '\'')
         {
            fail();
         }
         ++m_position;
         const std::string_view value = readUntil(std::string_view{&quote, 1});
         ++m_position;
         element.attributes.emplace_back(std::move(key), decode(value));
      }

      while (true)
      {
         element.text += decode(readUntil("<"));
         if (startsWith("</"))
         {
            skipPast(">");
            return element;
         }
         if (startsWith("<![CDATA["))
         {
            m_position += 9;
            const std::size_t end = m_text.find("]]>", m_position);
            if (end == std::string_view::npos)
            {
               fail();
            }
            element.text += m_text.substr(m_position, end - m_position);
            m_position = end + 3;
         }
         else if (not skipMarkup())
         {
            element.children.push_back(readElement(depth + 1));
         }
      }
   }

   std::string_view m_text;
   std::size_t m_position{0};
};

// --- MusicXML.

// Onsets are counted in this many parts of a quarter note, which every usual
// number of divisions divides.
constexpr long long TICKS_PER_QUARTER = 30240;
constexpr int MAX_FIFTHS = 7;
// MIDI number of the open low E string, E2.
constexpr int LOW_E = 40;
// Guitar music is written an octave above where it sounds.
constexpr int WRITTEN_OCTAVE = -SEMITONES;

std::optional<double> numberIn(const Element* element)
{
   if (element == nullptr)
   {
      return std::nullopt;
   }
   std::string_view text = trim(element->text);
   if (text.starts_with('+'))
   {
      text.remove_prefix(1);
   }
   double value = 0.0;
   const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
   if (result.ec != std::errc{} or result.ptr != text.data() + text.size()
       or not std::isfinite(value) or std::abs(value) > 1e9)
   {
      return std::nullopt;
   }
   return value;
}

int integerIn(const Element* element, int fallback)
{
   const std::optional<double> value = numberIn(element);
   return value.has_value() ? static_cast<int>(std::lround(*value)) : fallback;
}

// The text of a child, without the space around it.
std::string textOf(const Element* element)
{
   return element == nullptr ? std::string{} : std::string{trim(element->text)};
}

struct WrittenNote
{
   std::string bar; // as the file numbers it
   int bar_index;
   long long tick; // within the bar
   int letter; // A..G as 0..6
   int alter;
   int pitch; // semitones above the open low E, with the octave the file says
};

struct Part
{
   std::optional<int> fifths;
   std::vector<WrittenNote> notes;
};

int semitonesAboveC(int letter)
{
   constexpr std::array<int, LETTER_COUNT> SEMITONES_ABOVE_C = {9, 11, 0, 2, 4, 5, 7};
   return SEMITONES_ABOVE_C.at(letter);
}

Part readPart(const Element& part)
{
   Part out;
   double divisions = 1.0;
   // How to get from the file's pitches to the sounding ones.
   std::optional<int> transposition;
   int clef_octave_change = 0;

   int bar_index = 0;
   for (const Element& bar : part.children)
   {
      if (bar.name != "measure")
      {
         continue;
      }
      long long cursor = 0;
      long long last_onset = 0;
      const auto ticks = [&](const Element& element) {
         const double duration = numberIn(element.child("duration")).value_or(0.0);
         return std::llround(duration * static_cast<double>(TICKS_PER_QUARTER) / divisions);
      };

      for (const Element& element : bar.children)
      {
         if (element.name == "attributes")
         {
            if (const std::optional<double> value = numberIn(element.child("divisions"));
                value.has_value() and *value > 0.0)
            {
               divisions = *value;
            }
            if (const Element* key = element.child("key");
                key != nullptr and not out.fifths.has_value())
            {
               out.fifths = integerIn(key->child("fifths"), 0);
            }
            if (const Element* transpose = element.child("transpose"))
            {
               transposition = integerIn(transpose->child("chromatic"), 0)
                  + (SEMITONES * integerIn(transpose->child("octave-change"), 0));
            }
            for (const Element& clef : element.children)
            {
               const std::string_view number = clef.attribute("number");
               if (clef.name == "clef" and (number.empty() or number == "1"))
               {
                  clef_octave_change = integerIn(clef.child("clef-octave-change"), 0);
               }
            }
         }
         else if (element.name == "backup")
         {
            cursor = std::max(cursor - ticks(element), 0LL);
         }
         else if (element.name == "forward")
         {
            cursor += ticks(element);
         }
         else if (element.name == "note" and element.child("grace") == nullptr)
         {
            long long onset = last_onset;
            if (element.child("chord") == nullptr)
            {
               onset = cursor;
               last_onset = cursor;
               cursor += ticks(element);
            }

            const Element* pitch = element.child("pitch");
            const std::string staff = textOf(element.child("staff"));
            const bool tied_from_before = std::ranges::any_of(
               element.children, [](const Element& child) {
                  return child.name == "tie" and child.attribute("type") == "stop";
               });
            const std::string step = pitch == nullptr ? "" : textOf(pitch->child("step"));
            if (pitch == nullptr or tied_from_before or element.child("cue") != nullptr
                or (not staff.empty() and staff != "1") or step.size() != 1
                or step.front() < 'A' or step.front() > 'G')
            {
               continue;
            }

            const int letter = step.front() - 'A';
            const int alter = integerIn(pitch->child("alter"), 0);
            const int octave = std::clamp(integerIn(pitch->child("octave"), 4), -2, 12);
            // A clef that is marked an octave lower means that the pitches
            // already are the sounding ones.
            const int to_sounding = transposition.value_or(
               clef_octave_change != 0 ? 0 : WRITTEN_OCTAVE);
            const std::string_view bar_number = bar.attribute("number");
            out.notes.push_back({
               .bar = bar_number.empty() ? std::to_string(bar_index + 1)
                                         : std::string{bar_number},
               .bar_index = bar_index,
               .tick = onset,
               .letter = letter,
               .alter = alter,
               .pitch = (SEMITONES * (octave + 1)) + semitonesAboveC(letter) + alter
                  - LOW_E + to_sounding,
            });
         }
      }
      ++bar_index;
   }
   return out;
}

// The note as the file spells it. Double sharps and flats are respelled.
Note spellingOf(const WrittenNote& note, int pitch)
{
   if (note.alter >= -1 and note.alter <= 1)
   {
      return makeNote(note.letter, static_cast<NoteModifier>(note.alter));
   }
   const int tone = (((pitch + toneIndex(Note::E)) % SEMITONES) + SEMITONES) % SEMITONES;
   return chromaticNote(tone);
}

// Nullopt if the note is too low or too high.
std::optional<NoteOctave> playable(const WrittenNote& written, int octave_shift)
{
   const int pitch = written.pitch + octave_shift;
   if (pitch < 0)
   {
      return std::nullopt;
   }
   const NoteOctave note = noteAtIndex(pitch, spellingOf(written, pitch));
   return isPlayableOnStaff(note) ? std::optional{note} : std::nullopt;
}

std::vector<std::vector<NoteOctave>> stepsOf(const std::vector<WrittenNote>& notes)
{
   // Files do not agree on how they mark the octave, so try the others if the
   // notes do not fit.
   constexpr std::array<int, 3> OCTAVE_SHIFTS = {0, SEMITONES, -SEMITONES};
   const auto fits = [&](int shift) {
      return std::ranges::all_of(notes, [&](const WrittenNote& note) {
         return playable(note, shift).has_value();
      });
   };
   const auto shift = std::ranges::find_if(OCTAVE_SHIFTS, fits);
   if (shift == OCTAVE_SHIFTS.end())
   {
      const auto bad = std::ranges::find_if(notes, [](const WrittenNote& note) {
         return not playable(note, 0).has_value();
      });
      throw Unreadable{
         "Bar " + bad->bar + " has a note that is too "
         + (bad->pitch < 0 ? "low" : "high") + " for a guitar in standard tuning."};
   }

   std::map<std::pair<int, long long>, std::vector<NoteOctave>> by_onset;
   for (const WrittenNote& written : notes)
   {
      const NoteOctave note = playable(written, *shift).value();
      std::vector<NoteOctave>& step = by_onset[{written.bar_index, written.tick}];
      if (not std::ranges::contains(step, noteOctaveIndex(note), noteOctaveIndex))
      {
         step.push_back(note);
      }
   }

   std::vector<std::vector<NoteOctave>> steps;
   for (auto& [onset, step] : by_onset)
   {
      std::ranges::sort(step, {}, noteOctaveIndex);
      steps.push_back(std::move(step));
   }
   return steps;
}

Piece readScore(std::string_view text)
{
   if (text.starts_with("PK"))
   {
      throw Unreadable{
         "This is a compressed score (.mxl). Export it as uncompressed MusicXML instead."};
   }
   const Element score = XmlReader{text}.read();
   if (score.name == "score-timewise")
   {
      throw Unreadable{"Time-wise MusicXML is not supported. Export a part-wise score."};
   }
   if (score.name != "score-partwise")
   {
      throw Unreadable{"This is not a MusicXML score."};
   }

   for (const Element& element : score.children)
   {
      if (element.name != "part")
      {
         continue;
      }
      const Part part = readPart(element);
      if (part.notes.empty())
      {
         continue;
      }
      std::string title = textOf(score.child("movement-title"));
      if (const Element* work = score.child("work"); work != nullptr and title.empty())
      {
         title = textOf(work->child("work-title"));
      }
      return {
         .title = std::move(title),
         .key_signature = keySignatureForFifths(part.fifths.value_or(0)),
         .steps = stepsOf(part.notes),
      };
   }
   throw Unreadable{"There are no notes in this score."};
}

} // namespace

KeySignature keySignatureForFifths(int fifths)
{
   // From seven flats to seven sharps.
   constexpr std::array<Note, (2 * MAX_FIFTHS) + 1> MAJOR_ROOTS = {
      Note::Cb, Note::Gb, Note::Db, Note::Ab, Note::Eb, Note::Bb, Note::F, Note::C,
      Note::G, Note::D, Note::A, Note::E, Note::B, Note::Fs, Note::Cs};
   const int index = std::clamp(fifths, -MAX_FIFTHS, MAX_FIFTHS) + MAX_FIFTHS;
   return keySignatureForKey(MAJOR_ROOTS.at(index), Key::MAJOR);
}

std::expected<Piece, std::string> readMusicXml(std::string_view text)
{
   try
   {
      return readScore(text);
   }
   catch (const Unreadable& problem)
   {
      return std::unexpected{problem.message};
   }
}
