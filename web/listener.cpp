#include "audio/noteDetector.hpp"
#include "audio/windowStream.hpp"
#include "music/note.hpp"

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <cstdint>
#include <string>
#include <vector>

// What the microphone test sees of the detector: it passes the sound on as it
// arrives, and is told what each window held.

namespace
{

class Listener
{
public:
   // Takes 16-bit mono samples at NoteDetector::SAMPLE_RATE. Returns the note
   // that a drill would hear in each window that ended in them, or an empty
   // text where there is none.
   emscripten::val hear(const emscripten::val& samples)
   {
      const auto heard = emscripten::convertJSArrayToNumberVector<std::int16_t>(samples);
      emscripten::val notes = emscripten::val::array();
      m_stream.add(heard, [&](WindowStream::Window window) {
         const std::vector<NoteOctave> note = m_detector.analyse(window, {});
         notes.call<void>("push", note.empty() ? std::string{} : pitchName(note.front()));
      });
      return notes;
   }

   void reset()
   {
      m_stream.reset();
      m_detector.reset();
   }

private:
   WindowStream m_stream;
   NoteDetector m_detector;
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
