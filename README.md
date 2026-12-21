# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

# Installation #

Install SFML:

Arch: `sudo pacman -S sfml`

Ubuntu: `sudo apt install libsfml-dev`

Generate the build files and build the project:
`mkdir build && cd build && cmake .. && cmake --build .`

# Usage #
Navigate to `build/bin` and run `./StaffFlashcard` in your terminal. Choose the audio input connected to your guitar (the last working device is remembered).

Use the Practice Setup window to choose what to practise:
- **Scales**: pick one root and one scale type.
- **Fret Positions**: pick one or more fret positions, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats.

Press **Start Practice** (or Enter) to begin, then play the notes as they appear on the staff. The current note glows when its pitch and octave are recognised; if a different pitch or octave is heard, a faint ghost note appears at that position. **Backspace** returns to the previous screen and **Escape** closes the window.
