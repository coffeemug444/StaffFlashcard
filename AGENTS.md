# AGENTS.md

## Build, test and run

- The app is a web page: the core in C++, compiled to WebAssembly, and an interface in plain HTML, CSS and JavaScript.
- Build, from the repo root, with Emscripten (`source ~/.local/share/emsdk/emsdk_env.sh` first): `emcmake cmake -S . -B build-web && cmake --build build-web -j`. There is no native build: CMake stops without Emscripten. Defaults to a Release build.
- Tests: `ctest --test-dir build-web --output-on-failure` (doctest, in `tests/`; Node runs them). Disable with `-DBUILD_TESTING=OFF`.
- CMake fetches doctest via `FetchContent` (network needed on a fresh configure). Requires CMake >= 3.28 and C++23.
- No globbing: add new `.cpp` files explicitly in `CMakeLists.txt` or `tests/CMakeLists.txt`, and new files of the page in `web/CMakeLists.txt`.
- `resource/font.ttf` has the musical glyphs; the build copies it to the page as `fonts/music.ttf`.
- `-DSTAFF_AUDIO_DEBUG=ON` logs note detection to the console.
- The page is built in `build-web/web`. Serve that folder, e.g. `python3 -m http.server --bind 127.0.0.1 -d build-web/web`: browsers only allow the microphone on `localhost` or over https.
- `tools/deploy_web.sh` builds and tests the web app and copies it to the server with `rsync`; `--dry-run` builds and tests too, but only lists what would be copied. The server is named in `deploy.conf`, which git ignores: the repository is public. This publishes, so only run it when asked to.
- `.clang-tidy` exists but is not wired into CMake. There is no formatter config.
- The tests only cover the core, also with recorded guitar notes: `tests/samples/N.wav` is fret N % 13 of string N / 13, counted from the low E. The page is not covered: check it in a browser with a microphone, or with Playwright and a stand-in for `getUserMedia` that plays the samples the session asks for.

## Layout and runtime flow

`flashcard_core` (`src/`) is a static library with everything that needs neither a page nor an audio device. Keep the browser out of it so it stays testable. `web/` is the app.

Core:
- `src/music/`: `note` (spellings, pitch and staff indices), `scales` (scales and modes, key signatures, spelling in a key), `fretboard` (strings and positions), `chords` (qualities and voicings), `intervals` (a root on one string with a note up to a minor 6th above it on the next, as chord sets), `noteLayout` (which heads of a chord are moved aside and in which column each accidental goes, for the staff).
- `src/audio/noteDetector`: analyses one 250 ms Hann window with exact-frequency Goertzel filters from 55 Hz (A1). Scores single notes, or checks a chord target and reports it after 3 stable windows.
- `src/audio/pitch`: the tuner's pitch measurement (autocorrelation). Unlike `noteDetector` it works for strings that are far out of tune.
- `src/audio/attackDetector`: notices a struck string by a rise of the level between 50 ms blocks.
- `src/audio/windowStream`: cuts the sound into windows, one for every 50 ms.
- `src/audio/inputGain`: amplifies a quiet input for the drills and the tuner, before the samples are rounded to 16 bits: with the browser's own gain turned off, a phone's microphone is so quiet that the detector, whose limits are fixed levels, takes all of it for silence. It brings the loudest playing to a quarter of full scale and keeps the background noise below what counts as silence.
- `src/game/`: `exercise` (what to practise, notes or chords; intervals are chords of two notes), `practiceSelection` (setup choices, their saved format, and building an exercise), `practiceSession` (the rules: random choice, a queue of the next single notes to read ahead, 500 ms timeout after each target, 3 consecutive correct guesses to advance, 3 consecutive detections of one wrong note for a mistake, feedback, when to reveal the places to play), `sessionListener` (analyses the sound for the session), `practiceHistory` (answer times and mistake rates, and the weights that make slow or often mistaken items come up more often), `settings`, `savedData` (the text that holds everything kept between visits, as the sections `[settings]`, `[selection]` and `[history]`). Time and the random seed are passed in.

Web (`web/`): plain HTML, CSS and JavaScript modules, without a framework or a build step. It has the four drills (scales, positions, strings with intervals, chords), the tuner, and a page that tests the microphone (`microphoneTest.html`, which nothing links to). That is all on purpose, to keep it simple. The desktop app that it replaced, last in `d074e3c`, also had pieces, importing scans, freeplay, sprints, a summary after practising and a progress screen: do not bring them back.
- `practice.cpp` (Embind) is everything the page needs of the core: `Practice` holds the settings, the choices, the history, the running session and the tuner's measurement, and says what to show. Keep rules out of the JavaScript. It keeps its data as the text of a `SavedData`, which the page puts in `localStorage`.
- `app.js` has the three screens: the setup, the practice and the tuner. The staff (`staff.js`) and the neck (`neck.js`) are the same two drawings on the first two: the setup shows on them what the choices cover, the practice what to play and where. On the tuner its scale (`tuner.js`) takes the place of the staff, and the neck shows which string is tuned. They are SVG in pixels, drawn anew when their size changes, and coloured by the CSS variables of `style.css`, which has both themes.
- The practice gets the whole window, so the staff and the neck change their size when the screen changes. While someone plays nothing may move: `Staff.startSession()` fits the staff to the notes of the drill once, and a problem with the input takes the place of the advice instead of a line of its own.
- `style.css` places everything by the areas of one grid on `main`, for each `data-screen`: one column on a phone, the staff beside the neck on a phone on its side, and a panel with the choices beside both from 64rem. `.panel` and `.bar` are `display: contents` where their children are placed one by one.
- `main` is `hidden` until the end of `app.js`, so that nothing can be pressed before it works. If it is still hidden after 8 s, CSS alone shows `.not-loaded`, as the script may be what is missing.
- The setup shows the main choice of a drill. What it can do without belongs into `#options`, whose summary (`chosenOptions()`) says what is on.
- Green is only for starting and for what is right, walnut for what was chosen. Right and wrong also differ by a tick and a cross.
- Finishing goes straight back to the setup. The history is not shown anywhere: it only decides what is asked more often.
- `listener.cpp` is what the microphone test sees of the core: it is given samples and returns the note that a drill would hear in each window. It gets the input as it is, without `inputGain`.
- `microphone.js` opens an input with the browser's sound processing turned off and says whether it really is; `captureWorklet.js` runs on the audio thread and only passes the samples on. The browser converts them to 44.1 kHz.
- With that processing off, a recording from Firefox was as good as one made without a browser. With it on, Chromium clipped one. Safari is untested.
- `microphoneTest.js`: the recording it saves is exactly what the detector was given.

Keys: `Enter` starts from the setup, or cheats while practising (counts as one correct guess), unless a button has the focus, which it then presses; `Backspace` goes back to the setup, `1`-`4` and the left and right arrows choose the drill, `T` opens and closes the tuner and `L` switches the theme.

## Gotchas

- The `[history]` section of the saved data identifies notes by `noteItem()` (`pitchName()`, plus `" @"` and the string name where the exercise allows only one place: `"B3 @G"`), and chords and intervals by their set name. Changing those texts orphans saved results.
- Minor 2nds on the low E string are left out of the intervals: the detector cannot tell one of the notes from both there.
- Intervals are not a mode: with any of `PracticeSelection::intervals` chosen, the strings mode builds a `ChordPractice` of two notes instead of single notes (`hasIntervals()`), with its roots on the chosen strings and spelled by the sharps and flats options.
- `spellNoteInKey()` respells a heard pitch; `spellInKey()` keeps a written note's spelling. Scale notes need the second (B# in C# harmonic minor must not become C natural).
- `Note` groups enharmonic spellings in flat/natural/sharp triplets, and `letterIndex()`, `getModifier()` and `makeNote()` rely on that order. Compare pitches with `toneIndex()` (0..11, A = 0) or `noteOctaveIndex()` (semitones above the open low E), never with enum values.
- Octaves run from E to D#, so `{Eb, 1}` and `{Ds, 0}` are the same pitch.
- `ROOT_NOTES` spellings are chosen so that major, minor and both pentatonic scales never need a double sharp or flat. Some modes would (C# Lydian, Ab Phrygian), so scales are spelled from `rootForKey()`, not from the `ROOT_NOTES` entry itself; the tests check that this works for every root. Chords and intervals may respell their root for the same reason (e.g. B# diminished 7th).
- The `[selection]` section stores indices into `ROOT_NOTES`, `SCALES`, `FRET_POSITION_NAMES`, `STRING_NAMES`, `INTERVALS` and `allChordQualities()`, and the values of `PracticeMode`. Reordering any of them changes the meaning of what browsers have saved; appending is safe.
- Low semitones are only about one DFT bin apart, so a low note leaks into its neighbours; `windowLeakage()` accounts for that when looking for extra chord notes.
- A single note that equals the previous one is not answered while the previous one rings on: only after an attack, a pause of 500 ms or other notes. `cheat()` skips this.
- Without advanced mode (`Settings::advanced`, off by default) only the first `BASIC_SCALE_COUNT` scales and the first `BASIC_CHORD_QUALITY_COUNT` chord qualities are offered, so what is basic must come first in `SCALES` and `allChordQualities()`. The page then hides the other buttons, and `removeAdvancedChoices()` deselects them.
- In WebAssembly `size_t` has 32 bits: a count of samples times a million overflows. What a seed gives depends on the standard library, so tests must not rely on it.
- `bs_assert` from `src/bs_assert.hpp` throws `std::logic_error` on failure and is not disabled by `NDEBUG`.
