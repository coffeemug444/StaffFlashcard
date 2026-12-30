# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

It runs in the browser: it shows notes, chords or intervals on the staff, listens to your guitar and moves on when you play them. The sound is analysed on your own device and sent nowhere.

# Installation #

You need CMake 3.28 or newer, [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), and an internet connection for the first configure.

`emcmake cmake -S . -B build-web && cmake --build build-web -j`

`python3 -m http.server --bind 127.0.0.1 -d build-web/web`

Then open http://localhost:8000. Browsers only allow the microphone on `localhost` or over https.

Run the tests with `ctest --test-dir build-web --output-on-failure`.

# Usage #

Choose a drill and what to practise, and press **Start practice**. The browser asks for the microphone the first time. While you practise or tune, the page shows the level of the input; choose the one there that your guitar is connected to. Your choices and the input are remembered in the browser.

What a drill can do without is under **Options**, which says what is on while it is closed.

- **Scales**: pick one root and one scale. The notes are written with the key signature, so only notes outside it carry an accidental. A root is respelled where the scale would otherwise need a double sharp or flat (C# Lydian becomes Db Lydian). **More scales** also offers the less common ones.
- **Positions**: pick one or more fret positions above the neck, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats. Optionally also pick one or more intervals, from the minor 2nd to the minor 6th: then each note is shown with a second note that far above it, to be found on its string and played together with the second note on the next string up. The high e string has none above it and is left out then.
- **Chords**: pick one or more chord types and one or more fret positions. All roots are included. The voicings must be played at the exact written pitches. **Top 3 strings only** restricts them to the highest three strings, which leaves out seventh chords. **More chord types** also offers the less common ones.

The notes are as large as the window allows. Single notes are shown with the next ones to their right, to read ahead. A right note gets a tick, and a wrong one appears in red with a cross. What you answer slowly comes up more often, and so do single notes that you often get wrong first. With **Show me where to play after 5 seconds**, the neck shows the place if you take longer.

**Tuner** opens a tuner for the open strings in standard tuning. You can start practising right from there.

## Keys ##

| Key | Does |
| --- | --- |
| Enter | Start practising. While practising, counts as playing the target correctly once (it takes three to move on); the answer is then not recorded. If a button has the focus, Enter presses that instead. |
| Backspace | Finish practising, or close the tuner. |
| 1-4, Left, Right | Choose the drill. |
| T | Open or close the tuner. |
| L | Switch between the light and the dark look. |

# Credits #

The text is set in [Figtree](https://github.com/erikdkennedy/figtree), under the SIL Open Font License.
