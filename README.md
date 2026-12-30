# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

It runs in the browser: it shows notes, chords or intervals on the staff, listens to your guitar and moves on when you play them. The sound is analysed on your own computer and sent nowhere.

# Installation #

You need CMake 3.28 or newer, [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), and an internet connection for the first configure.

`emcmake cmake -S . -B build-web && cmake --build build-web -j`

`python3 -m http.server --bind 127.0.0.1 -d build-web/web`

Then open http://localhost:8000. Browsers only allow the microphone on `localhost` or over https.

Run the tests with `ctest --test-dir build-web --output-on-failure`. They can also be built without Emscripten, with a C++23 compiler: `cmake -S . -B build && cmake --build build -j`, and then `ctest --test-dir build --output-on-failure`.

# Usage #

Choose a drill and what to practise, and press **Start practice**. The browser asks for the microphone the first time; choose the input that your guitar is connected to at the top of the page, where its level is shown. Your choices and the input are remembered in the browser.

- **Scales**: pick one root and one scale. The notes are written with the key signature, so only notes outside it carry an accidental. A root is respelled where the scale would otherwise need a double sharp or flat (C# Lydian becomes Db Lydian). **More scales** also offers the less common ones.
- **Positions**: pick one or more fret positions, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats. Optionally also pick one or more intervals, from the minor 2nd to the minor 6th: then each note is shown with a second note that far above it, to be found on its string and played together with the second note on the next string up. The high e string has none above it and is left out then.
- **Chords**: pick one or more chord types and one or more fret positions. All roots are included. The voicings must be played at the exact written pitches. **Top 3 strings only** restricts them to the highest three strings, which leaves out seventh chords. **More chord types** also offers the less common ones.

Single notes are shown with the next ones to their right, to read ahead. Wrong notes appear as faint ghosts. Notes and chords that you answer slowly, or often get wrong first, come up more often. With **Show me where to play after 5 seconds**, the neck shows the place if you take longer.

**Tuner** opens a tuner for the open strings in standard tuning.

## Keys ##

| Key | Does |
| --- | --- |
| Enter | Start practising. While practising, counts as playing the target correctly once (it takes three to move on); the answer is then not recorded. |
| Backspace | Finish practising, or close the tuner. |
| 1-4, Left, Right | Choose the drill. |
| T | Open or close the tuner. |
| L | Switch between the light and the dark look. |

# Credits #

The text is set in [Edwin](https://github.com/MuseScoreFonts/Edwin), under the SIL Open Font License.
