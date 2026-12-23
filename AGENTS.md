# AGENTS.md

## Build and run

- Configure/build from repo root: `cmake -S . -B build && cmake --build build -j`
- Binary: `build/bin/StaffFlashcard`. Run it **from `build/bin`** (`cd build/bin && ./StaffFlashcard`): the code opens `font.ttf` and `saved_device.dat` by relative path, and asserts if either is missing.
- CMake fetches SFML 3.0.0 and fmt 12.1.0 via `FetchContent` (network needed on a fresh configure; the system SFML package from the README is not used by CMake). Requires CMake >= 3.28 and C++23.
- No globbing: add new `.cpp` files explicitly to `add_executable` in `CMakeLists.txt`.
- Resource files in `resource/` are copied to `build/bin` at configure time; re-run configure after changing them. `saved_device.dat` and `saved_selection.dat` are read from the current working directory.
- All targets compile with `-Wall -Wextra -Wpedantic -O3 -march=native -pg` (gprof). `-march=native` makes the binary CPU-specific; rebuild on the target machine. There is no test suite, lint target, or formatter; `.clang-tidy` exists but is not wired into CMake. Verification is build + manual run with an audio input device (headless environments cannot exercise it).
- Compile-time audio debug logging: uncomment `#define DEBUG` in `src/audio/audioProcessor.cpp`.

## Layout and runtime flow

- `src/main.*`: `Main` owns the 3-stage UI state machine `AUDIO_SETUP` -> `NOTES_SETUP` -> `RUNNING`; stages switch via callbacks bound in the `Main` constructor. Member declaration order matters because `AudioSetup` can invoke a callback during construction.
- `src/audio/`: `AudioSetup` reads `saved_device.dat`; if that device is available it auto-selects and skips the device picker, otherwise shows device buttons. Selecting a device overwrites `saved_device.dat` in the **current working directory** (`build/bin`). `AudioProcessor` (SFML `SoundRecorder`) analyzes a sliding 250 ms Hann-windowed buffer every 50 ms at 44.1 kHz, scores individual notes and octaves from 55 Hz (A1) with exact-frequency Goertzel harmonics, and invokes `Staff::guessNote(NoteOctave)`.
- `src/music/`: note/music-theory helpers in `types.*` (enharmonic `Note` spellings, keys, fret positions, note sets); `glyphs.hpp` holds Unicode musical glyph constants.
- `src/ui/`: `Clickable` implements shared button hover/press/toggle/disabled/radio behavior and styling for `Button`, `ToggleButton`, and `Checkbox`; `theme.hpp` holds the palette and `text.hpp` provides text creation/alignment helpers. `StaffSetup` is organised into three tabbed modes (Scales, Fret Positions, Strings) with selectors retained per mode; root and scale selectors are single-choice (radio) controls, while positions and strings are multi-select. It also has a shared Sharps/Flats filter in the position/string tabs, a Back button, and a single primary Start Practice button disabled until a valid selection is made. `font.hpp` exposes the lazily loaded global font (`ui::font()`).
- `src/game/staff.cpp`: `Staff` shows random notes, requires a 500 ms timeout after each note and 3 consecutive correct guesses before advancing (an internal accuracy detail, not surfaced in the UI). It also draws the selected set name, a controls hint, and live recognition feedback: a subtle glow around the target note when the current pitch and octave are recognised, or a faint ghost note at the recognised pitch/octave when it does not match. Keys: `Enter` starts from the notes setup or cheats while running (counts as a correct guess), `Backspace` goes back a stage, `Escape` closes.

## Gotchas

- Fret-position note sets are matched by name via `fretPositionFromName` against `FRET_POSITION_NAMES` in `src/music/types.*` (`"IIX"` is the displayed name for position 8); `StaffSetup` and `Staff` share this table, so keep the name/position mapping and the `"no same fret twice"` logic in `Staff::setRandomNote` in sync.
- `Note` enum contains enharmonic spellings grouped in flat/natural/sharp triplets; pitch comparisons go through `toneIndex()` (0..11, A = 0) / `noteOctaveIndex()`, not enum values. `getModifier()` relies on that enum ordering.
- `getNotesForKey` derives scales from scale-degree templates and the root's letter/pitch, throwing if any degree would need a double sharp or flat. `StaffSetup` exposes 12 root spellings chosen so major, minor, and both pentatonic scales always use at most single accidentals; do not add roots without checking that invariant.
- Assertions use `bs_assert` from `src/bs_assert.hpp`, which throws `std::logic_error` on failure (not disabled by `NDEBUG`). Audio `setDevice` / `start` return values are still stored before asserting.
- Rendering uses Unicode musical glyphs from `resource/font.ttf`; missing glyphs come from that font file.
