# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

# Installation #

You need CMake 3.28 or newer, a C++23 compiler, and an internet connection for the first configure, which downloads SFML. On Linux you also need [SFML's own build dependencies](https://www.sfml-dev.org/tutorials/3.0/getting-started/build-from-source/).

`cmake -S . -B build && cmake --build build -j`

Run the tests with `ctest --test-dir build --output-on-failure`.

# Usage #
Run `build/bin/StaffFlashcard`. Choose the audio input connected to your guitar (the last working device is remembered). The last selection for each exercise type, your settings and your answer times are also remembered. Everything is stored in `.dat` files next to the program.

Use the Practice Setup window to choose what to practise:
- **Scales**: pick one root and one scale type.
- **Fret Positions**: pick one or more fret positions, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats.
- **Chords**: pick one or more chord qualities and one or more fret positions. All roots and all strings are included automatically. Includes major, minor, diminished, augmented, and seventh chords on any combination of strings; voicings must be played at the exact written pitches and octaves. The **Top 3 strings only** checkbox restricts voicings to the highest three strings and disables seventh-chord qualities.
- **Freeplay**: pick a key, then play anything to see it on the staff. Notes outside the key show accidentals.

Below the choices are some options:
- **Smart practice**: notes and chords that you answer slowly come up more often.
- **Fretboard hint**: after five seconds, a fretboard shows where to play. Never shown during a sprint.
- **Animated notes**: answered notes fly off and new ones glide in.
- **60-second sprint**: answer as many as you can in a minute. The best score is kept for each exercise.

Press **Start Practice** (or Enter) to begin, then play the notes or chords as they appear on the staff. Recognised notes glow. When practising single notes, wrong notes appear as faint ghosts. After at least five answers, leaving the exercise shows a summary: a heatmap of the fretboard with your answer times, and your slowest notes or chords.

**Tuner** opens a tuner for the open strings in standard tuning, and **Theme** switches between a dark and a light look. **Backspace** returns to the previous screen and **Escape** closes the window.
