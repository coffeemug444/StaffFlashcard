# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

# Installation #

You need CMake 3.28 or newer, a C++23 compiler, and an internet connection for the first configure, which downloads SFML. On Linux you also need [SFML's own build dependencies](https://www.sfml-dev.org/tutorials/3.0/getting-started/build-from-source/).

`cmake -S . -B build && cmake --build build -j`

Run the tests with `ctest --test-dir build --output-on-failure`.

# Usage #
Run `build/bin/StaffFlashcard`. Choose the audio input connected to your guitar: the app listens to it and shows its input level, so you can check that it is the right one before you continue. The last working device is remembered and used straight away the next time. The last selection for each exercise type, your settings, the window's size and position, and your results are also remembered. Everything is stored in `.dat` files next to the program.

Use the Practice Setup window to choose what to practise:
- **Scales**: pick one root and one scale type: major, the three minors, the pentatonics or a mode. The notes are written with the key signature, so only notes outside it carry an accidental. A root is respelled where the scale would otherwise need a double sharp or flat (C# Lydian becomes Db Lydian).
- **Positions**: pick one or more fret positions, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats.
- **Chords**: pick one or more chord qualities and one or more fret positions. All roots and all strings are included automatically. Includes major, minor, diminished, augmented, and seventh chords on any combination of strings; voicings must be played at the exact written pitches and octaves. The **Top 3 strings only** checkbox restricts voicings to the highest three strings and disables seventh-chord qualities.
- **Freeplay**: pick a key, then play anything to see it on the staff. Notes outside the key show accidentals.
- **Intervals**: pick one or more intervals, from the minor 2nd to the octave, and one or more fret positions. Two notes are shown, to be played together on neighbouring strings (at most one string between them). All roots are included.
- **Pieces**: pick a piece to play through from its first note to its last. Put MusicXML files (`.musicxml` or `.xml`, uncompressed, written for guitar in standard tuning) in the `pieces` folder next to the program; the first twelve are listed. The staff shows the note to play and the next three. Notes that start together are shown and played together. There is no rhythm: play at your own pace. To play a note again while it still rings, strike it again or pause briefly. Rests, grace notes and repeats are left out, the first staff of the first part is used, and only the fretboard hint applies. Finishing the piece shows the summary; these answers do not count towards Progress.

Below the choices are some options; hover over one to see what it does:
- **Smart practice**: notes and chords that you answer slowly, or often get wrong first, come up more often.
- **Fretboard hint**: after five seconds, a fretboard shows where to play. Never shown during a sprint.
- **60-second sprint**: answer as many as you can in a minute. The best score is kept for each exercise.
- **Read ahead**: single notes are shown with the next three to their right. When you answer, the row moves up by one. With several strings or positions, each coming note is labelled with where to play it.

Press **Start Practice** (or Enter) to begin, then play the notes or chords as they appear on the staff. Recognised notes glow. When practising single notes, wrong notes appear as faint ghosts, and a wrong note that you clearly played counts as a miss. After at least five answers, leaving the exercise shows a summary: a heatmap of the fretboard with your answer times, your slowest notes or chords and how often you missed them, and for chords and intervals a diagram of the slowest one.

**Progress** adds up everything you have practised so far: how quickly you find each note on the fretboard, the notes and chords that take you longest, and, once you have practised on two different days, a chart of your average answer time per day. In the Strings and Positions exercises a note is remembered separately for each place it is played.

**Tuner** opens a tuner for the open strings in standard tuning, and **Theme** switches between a dark and a light look.

## Keys ##

| Key | Does |
| --- | --- |
| Enter | Start from the practice setup, continue from the audio setup, play again from the summary. While practising, counts as playing the target correctly once (it takes three to move on); the answer is then not recorded. |
| Backspace | Back to the previous screen; while practising, finishes the exercise. |
| Escape | Closes the window. |
| 1-7, Left, Right | Choose the exercise type on the practice setup. |
| T, P | Open the tuner or the progress screen from the practice setup. |
| L | Switch between the light and the dark look. |
| F11 | Fullscreen on and off. |
