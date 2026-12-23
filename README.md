# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

# Installation #

Install SFML:

Arch: `sudo pacman -S sfml`

Ubuntu: `sudo apt install libsfml-dev`

Generate the build files and build the project:
`mkdir build && cd build && cmake .. && cmake --build .`

# Usage #
Navigate to `build/bin` and run `./StaffFlashcard` in your terminal. Choose the audio input connected to your guitar (the last working device is remembered). The last selection for each exercise type is also remembered between runs.

Use the Practice Setup window to choose what to practise:
- **Scales**: pick one root and one scale type.
- **Fret Positions**: pick one or more fret positions, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats.
- **Chords**: pick one or more chord qualities and one or more fret positions. All roots and all strings are included automatically. Includes major, minor, diminished, augmented, and seventh chords on any combination of strings; voicings must be played at the exact written pitches and octaves. The **Top 3 strings only** checkbox restricts voicings to the highest three strings and disables seventh-chord qualities.

Press **Start Practice** (or Enter) to begin, then play the notes or chords as they appear on the staff. Recognised notes glow; wrong notes or extra chord tones appear as faint ghosts. **Backspace** returns to the previous screen and **Escape** closes the window.
