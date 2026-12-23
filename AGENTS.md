# AGENTS.md

## Build, test and run

- Configure/build from repo root: `cmake -S . -B build && cmake --build build -j`. Defaults to a Release build.
- Tests: `ctest --test-dir build --output-on-failure` (doctest, in `tests/`). Disable with `-DBUILD_TESTING=OFF`.
- Binary: `build/bin/StaffFlashcard`. It finds `font.ttf`, the `pieces` folder, `saved_device.dat`, `saved_selection.dat`, `settings.dat` and `practice_history.dat` next to the executable (`appFile()` in `src/platform/appPaths.*`), so the working directory does not matter. Missing `.dat` files are created. They are saved by writing a `.tmp` file and renaming it.
- CMake fetches SFML 3.0.0 and doctest via `FetchContent` (network needed on a fresh configure). Requires CMake >= 3.28 and C++23.
- No globbing: add new `.cpp` files explicitly in `CMakeLists.txt` or `tests/CMakeLists.txt`.
- `resource/font.ttf` is copied to `build/bin` at configure time.
- Options: `-DSTAFF_AUDIO_DEBUG=ON` logs note detection to stderr; `-DSTAFF_PROFILING=ON` adds gprof instrumentation.
- Windows cross-build: `cmake -S . -B build-windows -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw-w64-toolchain.cmake`.
- `.clang-tidy` exists but is not wired into CMake. There is no formatter config.
- Rendering and real audio are not covered by tests; check them by running the app with an audio input device.

## Layout and runtime flow

`flashcard_core` is a static library with everything that needs neither a window nor an audio device. Keep SFML out of it so it stays testable. The rest is linked into the app directly.

Core:
- `src/music/`: `note` (spellings, pitch and staff indices), `scales` (scales and modes, key signatures, spelling in a key), `fretboard` (strings and positions), `chords` (qualities and voicings), `intervals` (two notes on neighbouring strings, as chord sets). `piece` is a piece reduced to its steps (what starts together, in order), and `musicXml` reads one from an uncompressed MusicXML file with its own small XML reader. `glyphs.hpp` holds Unicode musical glyphs.
- `src/audio/noteDetector`: analyses one 250 ms Hann window with exact-frequency Goertzel filters from 55 Hz (A1). Scores single notes, or checks a chord target and reports it after 3 stable windows.
- `src/audio/pitch`: the tuner's pitch measurement (autocorrelation). Unlike `noteDetector` it works for strings that are far out of tune.
- `src/audio/attackDetector`: notices a struck string by a rise of the level between 50 ms blocks.
- `src/audio/detectionChannel`: the only state shared with the audio thread. Each target has a generation; detections and attacks for an older target are dropped. While tuning it carries pitch readings instead.
- `src/game/`: `exercise` (what to practise, a variant of notes, chords, freeplay or a piece; intervals are chords of two notes), `practiceSelection` (setup choices, which section each mode belongs to, their file format, and building an exercise), `practiceSession` (the rules: random choice, a queue of the next notes when reading ahead, 500 ms timeout after each target, 3 consecutive correct guesses to advance, 3 consecutive detections of one wrong note for a mistake, feedback, sprints, when to reveal the places to play; a piece is played step by step, always reads ahead, ends after its last step and is not recorded per item), `practiceHistory` (answer times and mistake rates, smart practice weights, best scores, one line per session), `sessionSummary`, `progress` (the history arranged for the progress screen), `settings`. Time, the date and the random seed are passed in.

App:
- `src/app.*`: `App` owns the window and the stages `AUDIO_SETUP` -> `HOME` -> `PRACTICE_SETUP` -> `RUNNING` -> `SUMMARY`, plus `TUNER` and `PROGRESS`, and cross-fades between them. With a working saved device it starts on the practice setup, in the section that was used last. It records while `RUNNING` or `TUNER`, and on the audio setup once a device was clicked, to show its input level. The saved device is selected at startup if available. Device failures return to the audio setup with a message. `App` also moves detections from the channel into the session.
- `src/audio/audioProcessor`: SFML `SoundRecorder` that runs the detector, or the pitch measurement while tuning, every 50 ms.
- `src/ui/`: `Interactive` is the interface of widgets, groups and screens. `Clickable` implements button behaviour and styling for the controls in `widgets.hpp`; `ButtonGroup` lays out a grid of toggles, single- or multi-choice. `AudioSetup` and `StaffSetup` are the setup screens; `HomeScreen` leads to the two sections of `StaffSetup` (`PracticeSection`: drills, and pieces with freeplay) and holds the tuner, progress, audio input, theme and keys buttons; `PracticeScreen` shows the session with `StaffView` and `ReactingNotes`; `SummaryScreen`, `ProgressScreen` and `TunerScreen` are the others. `drawFretboard` is shared by the hint, the chord diagram and the heatmaps (`drawHeatmap`).
- `src/ui/canvas.hpp`: every screen is laid out on a 960x640 canvas that is scaled to the window.
- `src/ui/theme`: both themes. Look colours up with `theme::current()` while drawing, never earlier, so that switching applies at once.

Keys: `Enter` starts from the practice setup, opens the last section from the home screen, or cheats while running (counts as one correct guess), `Backspace` goes back a stage (from `RUNNING` to the summary if at least 5 targets were answered, from the practice setup to the home screen), `Escape` closes, `F11` toggles fullscreen and `L` the theme. On the home screen `1` and `2` open a section and `F1` shows the keys. On the practice setup, `1`-`5` and the left and right arrows choose the mode within the section and the up and down arrows scroll the pieces. `T` opens the tuner and `P` the progress screen from either; they return to where they were opened.

## Gotchas

- `practice_history.dat` identifies notes by `noteItem()` (`pitchName()`, plus `" @"` and the string name where the exercise allows only one place: `"B3 @G"`), chords and intervals by their set name, and sprint scores by `describeExercise()`. Changing those texts orphans saved results. Old `time` lines are still read; items are written as `item` lines.
- Minor 2nds on the low E string are left out of the intervals: the detector cannot tell one of the notes from both there.
- `spellNoteInKey()` respells a heard pitch; `spellInKey()` keeps a written note's spelling. Scale notes need the second (B# in C# harmonic minor must not become C natural).
- `Note` groups enharmonic spellings in flat/natural/sharp triplets, and `letterIndex()`, `getModifier()` and `makeNote()` rely on that order. Compare pitches with `toneIndex()` (0..11, A = 0) or `noteOctaveIndex()` (semitones above the open low E), never with enum values.
- Octaves run from E to D#, so `{Eb, 1}` and `{Ds, 0}` are the same pitch.
- `ROOT_NOTES` spellings are chosen so that every scale needs at most single accidentals; the tests check this. Chords may respell their root for the same reason (e.g. B# diminished 7th).
- `saved_selection.dat` stores indices into `ROOT_NOTES`, `SCALES`, `FRET_POSITION_NAMES`, `STRING_NAMES`, `INTERVALS` and `allChordQualities()`, the values of `PracticeMode`, and the file name of the chosen piece. Reordering any of them changes the meaning of saved files; appending is safe.
- Scales are spelled from `rootForKey()`, not from the `ROOT_NOTES` entry itself, because some modes need the other spelling of the root.
- Low semitones are only about one DFT bin apart, so a low note leaks into its neighbours; `windowLeakage()` accounts for that when looking for extra chord notes.
- A target that equals the previous one is not answered while the previous one rings on: only after an attack, a pause of 500 ms or other notes. `cheat()` skips this.
- MusicXML files mark the guitar's octave transposition in different ways or not at all; see `readMusicXml()` before changing how octaves are read.
- Change `PracticeSelection::mode` with `setMode()`, which also remembers it as the last mode of its section.
- `StaffSetup::setPieces` and `scrollPieces` replace the piece buttons, so, like `setDevices` below, they must not be called from a callback of that screen. `buildExercise()` returns nothing for a piece: `StaffSetup::activate()` loads the file through its `load_piece` callback.
- `AudioSetup::setDevices` destroys its buttons, so it must not be called from their click callback. `App::pickDevice` therefore reports errors itself instead of calling `showAudioSetup()` or `listen()`.
- `bs_assert` from `src/bs_assert.hpp` throws `std::logic_error` on failure and is not disabled by `NDEBUG`. `main` reports uncaught exceptions and exits with an error.
