# AGENTS.md

## Build, test and run

- Configure/build from repo root: `cmake -S . -B build && cmake --build build -j`. Defaults to a Release build.
- Tests: `ctest --test-dir build --output-on-failure` (doctest, in `tests/`). Disable with `-DBUILD_TESTING=OFF`.
- Binary: `build/bin/StaffFlashcard`. It finds `font.ttf`, `saved_device.dat`, `saved_selection.dat`, `settings.dat` and `practice_history.dat` next to the executable (`appFile()` in `src/platform/appPaths.*`), so the working directory does not matter. Missing `.dat` files are created.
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
- `src/music/`: `note` (spellings, pitch and staff indices), `scales` (scales, key signatures, spelling in a key), `fretboard` (strings and positions), `chords` (qualities and voicings). `glyphs.hpp` holds Unicode musical glyphs.
- `src/audio/noteDetector`: analyses one 250 ms Hann window with exact-frequency Goertzel filters from 55 Hz (A1). Scores single notes, or checks a chord target and reports it after 3 stable windows.
- `src/audio/pitch`: the tuner's pitch measurement (autocorrelation). Unlike `noteDetector` it works for strings that are far out of tune.
- `src/audio/detectionChannel`: the only state shared with the audio thread. Each target has a generation; detections for an older target are dropped. While tuning it carries pitch readings instead.
- `src/game/`: `exercise` (what to practise, a variant of notes, chords or freeplay), `practiceSelection` (setup choices, their file format, and building an exercise), `practiceSession` (the rules: random choice, 500 ms timeout after each target, 3 consecutive correct guesses to advance, feedback, sprints, when to reveal the places to play), `practiceHistory` (answer times, smart practice weights, best scores), `sessionSummary`, `settings`. Time and the random seed are passed in.

App:
- `src/app.*`: `App` owns the window and the stages `AUDIO_SETUP` -> `PRACTICE_SETUP` -> `RUNNING` -> `SUMMARY`, plus `TUNER`, and cross-fades between them. It records only while `RUNNING` or `TUNER`. The saved device is selected at startup if available. Device failures return to the audio setup with a message. `App` also moves detections from the channel into the session.
- `src/audio/audioProcessor`: SFML `SoundRecorder` that runs the detector, or the pitch measurement while tuning, every 50 ms.
- `src/ui/`: `Interactive` is the interface of widgets, groups and screens. `Clickable` implements button behaviour and styling for the controls in `widgets.hpp`; `ButtonGroup` lays out a grid of toggles, single- or multi-choice. `AudioSetup` and `StaffSetup` are the setup screens; `PracticeScreen` shows the session with `StaffView` and `ReactingNotes`; `SummaryScreen` and `TunerScreen` are the others. `drawFretboard` is shared by the hint and the heatmap.
- `src/ui/canvas.hpp`: every screen is laid out on a 960x640 canvas that is scaled to the window.
- `src/ui/theme`: both themes. Look colours up with `theme::current()` while drawing, never earlier, so that switching applies at once.

Keys: `Enter` starts from the practice setup or cheats while running (counts as one correct guess), `Backspace` goes back a stage (from `RUNNING` to the summary if at least 5 targets were answered), `Escape` closes.

## Gotchas

- `practice_history.dat` identifies notes by `pitchName()`, chords by their set name and sprint scores by `describeExercise()`. Changing those texts orphans saved results.
- `Note` groups enharmonic spellings in flat/natural/sharp triplets, and `letterIndex()`, `getModifier()` and `makeNote()` rely on that order. Compare pitches with `toneIndex()` (0..11, A = 0) or `noteOctaveIndex()` (semitones above the open low E), never with enum values.
- Octaves run from E to D#, so `{Eb, 1}` and `{Ds, 0}` are the same pitch.
- `ROOT_NOTES` spellings are chosen so that every scale needs at most single accidentals; the tests check this. Chords may respell their root for the same reason (e.g. B# diminished 7th).
- `saved_selection.dat` stores indices into `ROOT_NOTES`, `SCALES`, `FRET_POSITION_NAMES`, `STRING_NAMES` and `allChordQualities()`, and the values of `PracticeMode`. Reordering any of them changes the meaning of saved files.
- Low semitones are only about one DFT bin apart, so a low note leaks into its neighbours; `windowLeakage()` accounts for that when looking for extra chord notes.
- `AudioSetup::setDevices` destroys its buttons, so it must not be called from their click callback.
- `bs_assert` from `src/bs_assert.hpp` throws `std::logic_error` on failure and is not disabled by `NDEBUG`. `main` reports uncaught exceptions and exits with an error.
