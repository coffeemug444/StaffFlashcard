#include "audio/noteDetector.hpp"
#include "audio/windowStream.hpp"
#include "music/note.hpp"

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

// What the page sees of the detector: it passes the sound on as it arrives, and
// is told what each window held.

namespace
{

emscripten::val namesOf(std::span<const NoteOctave> notes)
{
   emscripten::val names = emscripten::val::array();
   for (const NoteOctave& note : notes)
   {
      names.call<void>("push", pitchName(note));
   }
   return names;
}

class Listener
{
public:
   // Takes 16-bit mono samples at NoteDetector::SAMPLE_RATE. Returns one object
   // for every window that ended in them:
   //    seconds   where the window ended, since the start or the last reset
   //    sounding  the note that a drill would hear, in a list, or no note
   //    struck    the notes that were struck just now, as for following a piece
   emscripten::val hear(const emscripten::val& samples)
   {
      const auto heard = emscripten::convertJSArrayToNumberVector<std::int16_t>(samples);
      emscripten::val windows = emscripten::val::array();
      m_stream.add(heard, [&](WindowStream::Window window) {
         const std::size_t end = NoteDetector::WINDOW_SAMPLES + (m_windows * WindowStream::HOP_SAMPLES);
         ++m_windows;
         emscripten::val result = emscripten::val::object();
         result.set("seconds", static_cast<double>(end) / NoteDetector::SAMPLE_RATE);
         result.set("sounding", namesOf(m_drill_detector.analyse(window, {})));
         result.set("struck", namesOf(m_piece_detector.struckNotes(window)));
         windows.call<void>("push", result);
      });
      return windows;
   }

   void reset()
   {
      m_stream.reset();
      m_drill_detector.reset();
      m_piece_detector.reset();
      m_windows = 0;
   }

private:
   WindowStream m_stream;
   // The app uses a detector for only one of these at a time.
   NoteDetector m_drill_detector;
   NoteDetector m_piece_detector;
   std::size_t m_windows{0};
};

} // namespace

EMSCRIPTEN_BINDINGS(flashcard)
{
   emscripten::constant("SAMPLE_RATE", static_cast<int>(NoteDetector::SAMPLE_RATE));
   emscripten::class_<Listener>("Listener")
      .constructor()
      .function("hear", &Listener::hear)
      .function("reset", &Listener::reset);
}
