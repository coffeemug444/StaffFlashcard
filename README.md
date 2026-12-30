# Staff Flashcard #

Flashcard program for memorising fretting positions of notes on the staff

# Installation #

You need CMake 3.28 or newer, a C++23 compiler, and an internet connection for the first configure, which downloads SFML. On Linux you also need [SFML's own build dependencies](https://www.sfml-dev.org/tutorials/3.0/getting-started/build-from-source/).

`cmake -S . -B build && cmake --build build -j`

Run the tests with `ctest --test-dir build --output-on-failure`.

## In the browser ##

The program is moving to the browser. There it has the drills (scales, fret positions, strings with their intervals, and chords) and the tuner. Following pieces and the results screens are only in the desktop program. With [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) installed:

`emcmake cmake -S . -B build-web && cmake --build build-web -j`

`python3 -m http.server --bind 127.0.0.1 -d build-web/web`

Then open http://localhost:8000. The sound is analysed on your own computer and sent nowhere.

The text is set in [Edwin](https://github.com/MuseScoreFonts/Edwin), under the SIL Open Font License.

# Usage #
Run `build/bin/StaffFlashcard`. Choose the audio input connected to your guitar: the app listens to it and shows its input level, so you can check that it is the right one before you continue. The last working device is remembered and used straight away the next time. The last selection for each exercise type, your settings, the window's size and position, and your results are also remembered. Everything is stored in `staff_flashcard.dat` next to the program.

The home screen then offers two kinds of practice, **Drill** and **Play**, and below them the tuner, your progress, the audio input, the theme and a list of the keys. The next time, the program opens straight into the kind you used last; **Back** returns to the home screen.

**Drill** asks for random notes, chords or intervals:
- **Scales**: pick one root and one scale type: major, the three minors, the pentatonics or a mode. The notes are written with the key signature, so only notes outside it carry an accidental. A root is respelled where the scale would otherwise need a double sharp or flat (C# Lydian becomes Db Lydian).
- **Positions**: pick one or more fret positions, optionally including sharps and flats.
- **Strings**: pick one or more strings, optionally including sharps and flats. Optionally also pick one or more intervals, from the minor 2nd to the minor 6th: then each note is shown with a second note that far above it, to be found on its string and played together with the second note on the next string up. The high e string has none above it and is left out then.
- **Chords**: pick one or more chord qualities and one or more fret positions. All roots and all strings are included automatically. Includes major, minor, diminished, augmented, and seventh chords on any combination of strings; voicings must be played at the exact written pitches and octaves. The **Top 3 strings only** checkbox restricts voicings to the highest three strings and disables seventh-chord qualities.

**Play** has no random questions:
- **Pieces**: pick a piece to play through from its first note to its last. Put MusicXML files (`.musicxml` or `.xml`, uncompressed, written for guitar in standard tuning) in the `pieces` folder next to the program; each piece has a row of its own, with a pencil button to rename it (type the new name, then `Enter` to save or `Escape` to cancel) and a bin button to delete it (it asks once more); scroll the list with the mouse wheel, the Up and Down keys or the bar beside it. The piece is shown as a sheet, three lines at a time, with the notes as they are written: values, stems, beams, dots and bar lines (rests are not shown, and a file that gives no note values is shown in whole notes). A marker shows the place you are at, what you have played is dimmed, steps that were passed over are red, and a bar under the title shows how far through the piece you are. The rhythm is only shown, not checked: play at your own pace, and the app follows you. It listens for notes being struck: the note of the current step moves on (both notes of a pair, half of the notes of a larger chord), without a pause between notes. If you go on without a note, or it was too quiet to hear, the next two notes you play, in order, move on to their steps and the one before counts as missed; one note alone never skips a step. Should it lose your place, it finds it again once it hears three steps in a row a little further on. Any other note changes nothing. `Enter` moves on by one step. Repeats are played twice, with their endings. Rests and grace notes are left out, the first staff of the first part is used, and only the fretboard hint applies. The hint shows each note in one place, chosen for the whole piece so that the hand stays in one position where it can. Finishing the piece shows the summary; these answers do not count towards Progress.
- **Freeplay**: pick a key, then play anything to see it on the staff. Notes outside the key show accidentals.

### Pieces from paper ###

**Import** on the Pieces page turns scans or photos of sheet music for guitar into a piece. Choose the pages of one piece in the file dialog, as images or PDFs; they are taken in the order of their file names. The line beside the Start button shows how far the import is, at a few seconds per page, and the new piece is then chosen in the list. The first import also installs the recogniser, about 600 MB, which takes a few minutes.

The notes are recognised on your computer by [homr](https://github.com/liebharc/homr), installed into `~/.local/share/staff-flashcard`. Importing needs Python 3, `pdftoppm` for PDFs, and `kdialog`, `zenity` or Python's tkinter for the file dialog. Recognition is good but not perfect, mostly a wrong accidental here and there: compare the piece with the paper, and correct it by opening the `.musicxml` file from the `pieces` folder in a notation editor such as MuseScore. Notes that come out too low or too high for the guitar are left out.

The same can be done from a terminal, where the pages are given in order and the piece can be named:

```
tools/scan_to_piece.py --name "Adelita" page1.jpg page2.jpg
```

`build/bin/StaffFlashcard --piece-info --steps FILE` lists what the app will ask for.

Below the choices of a drill are some options; hover over one to see what it does:
- **Fretboard hint**: after five seconds, a fretboard shows where to play. Never shown during a sprint.
- **60-second sprint**: answer as many as you can in a minute. The best score is kept for each exercise.

Notes and chords that you answer slowly, or often get wrong first, come up more often. Single notes are shown with the next three to their right, to read ahead. When you answer, the row moves up by one. With several strings or positions, each coming note is labelled with where to play it.

Press **Start Practice** (or Enter) to begin, then play the notes or chords as they appear on the staff. Recognised notes glow. When practising single notes, wrong notes appear as faint ghosts, and a wrong note that you clearly played counts as a miss. After at least five answers, leaving the exercise shows a summary: a heatmap of the fretboard with your answer times, your slowest notes or chords and how often you missed them, and for chords and intervals a diagram of the slowest one.

**Progress** adds up everything you have practised so far: how quickly you find each note on the fretboard, the notes and chords that take you longest, and, once you have practised on two different days, a chart of your average answer time per day. In the Strings and Positions exercises a note is remembered separately for each place it is played.

On the home screen, **Tuner** opens a tuner for the open strings in standard tuning, **Audio input** lets you choose another input, **Theme** switches between a dark and a light look, and **Keys** lists the keys below.

## Keys ##

| Key | Does |
| --- | --- |
| Enter | Start from the practice setup, continue from the audio setup or the home screen, play again from the summary. While practising, counts as playing the target correctly once (it takes three to move on); the answer is then not recorded. In a piece it moves on by one step. |
| Backspace | Back to the previous screen; while practising, finishes the exercise. |
| Escape | Closes the window. |
| 1, 2 | Open Drill or Play from the home screen. |
| 1-4, Left, Right | Choose the exercise type on the practice setup. |
| Up, Down | Scroll the list of pieces. |
| T, P | Open the tuner or the progress screen from the home screen or the practice setup. |
| F1 | Show or hide the list of keys on the home screen. |
| L | Switch between the light and the dark look. |
| F11 | Fullscreen on and off. |
