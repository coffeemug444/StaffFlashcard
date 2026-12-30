---
name: Staff Flashcard
description: Cream sheet music on a walnut stand, large enough to read with a guitar in the hands.
colors:
  background: "rgb(243 234 216)"
  card: "rgb(250 244 231)"
  edge: "rgb(221 206 178)"
  text: "rgb(43 35 28)"
  text-secondary: "rgb(92 76 60)"
  text-error: "rgb(160 38 26)"
  title: "rgb(122 70 38)"
  staff-line: "rgb(128 110 92)"
  clef: "rgb(62 50 40)"
  note: "rgb(30 25 22)"
  right: "rgb(40 128 66)"
  wrong: "rgb(182 52 30)"
  board: "rgb(211 180 137)"
  fret: "rgb(158 126 88)"
  string: "rgb(104 82 60)"
  inlay: "rgb(236 217 184)"
  region: "rgb(138 90 54 / 0.34)"
  marker: "rgb(112 36 18)"
  marker-scale: "rgb(146 94 56)"
  button: "rgb(239 229 208)"
  button-hover: "rgb(230 215 186)"
  button-outside: "rgb(229 214 184)"
  button-outside-hover: "rgb(220 201 166)"
  tab: "rgb(255 252 245)"
  tab-shadow: "rgb(80 55 25 / 0.2)"
  chosen: "rgb(138 90 54)"
  chosen-hover: "rgb(122 78 44)"
  on-chosen: "rgb(253 247 234)"
  primary: "rgb(46 110 72)"
  primary-hover: "rgb(36 94 60)"
  on-primary: "rgb(253 247 234)"
  night-background: "rgb(30 24 20)"
  night-card: "rgb(39 32 27)"
  night-edge: "rgb(66 54 44)"
  night-text: "rgb(240 230 212)"
  night-text-secondary: "rgb(196 180 156)"
  night-text-error: "rgb(240 134 114)"
  night-title: "rgb(226 176 130)"
  night-staff-line: "rgb(140 122 102)"
  night-clef: "rgb(226 212 190)"
  night-note: "rgb(246 238 222)"
  night-right: "rgb(110 196 128)"
  night-wrong: "rgb(238 122 94)"
  night-board: "rgb(84 62 43)"
  night-fret: "rgb(142 116 86)"
  night-string: "rgb(178 158 130)"
  night-inlay: "rgb(158 130 98)"
  night-region: "rgb(218 164 116 / 0.3)"
  night-marker: "rgb(250 190 130)"
  night-marker-scale: "rgb(196 146 102)"
  night-button: "rgb(58 47 39)"
  night-button-hover: "rgb(74 60 49)"
  night-button-outside: "rgb(58 47 39)"
  night-button-outside-hover: "rgb(74 60 49)"
  night-tab: "rgb(86 68 53)"
  night-tab-shadow: "rgb(0 0 0 / 0.3)"
  night-chosen: "rgb(138 88 50)"
  night-chosen-hover: "rgb(152 100 60)"
  night-on-chosen: "rgb(253 247 234)"
  night-primary: "rgb(48 116 74)"
  night-primary-hover: "rgb(54 123 79)"
  night-on-primary: "rgb(253 247 234)"
typography:
  tuner-title:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "4rem"
    fontWeight: 700
    lineHeight: 1.25
  title:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "2.125rem"
    fontWeight: 700
    lineHeight: 1.25
  detail:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.5rem"
    fontWeight: 600
    lineHeight: 1.35
  covers:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.1875rem"
    fontWeight: 600
    lineHeight: 1.45
  start:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.125rem"
    fontWeight: 600
    lineHeight: 1.45
  name:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.125rem"
    fontWeight: 700
    lineHeight: 1.45
  heading:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.0625rem"
    fontWeight: 600
    lineHeight: 1.45
  control:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.0625rem"
    fontWeight: 500
    lineHeight: 1.45
  tab:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1rem"
    fontWeight: 600
    lineHeight: 1.45
  body:
    fontFamily: "Figtree, system-ui, sans-serif"
    fontSize: "1.0625rem"
    fontWeight: 400
    lineHeight: 1.45
rounded:
  checkbox: "0.3125rem"
  tab: "0.4375rem"
  control: "0.5625rem"
  tabs: "0.6875rem"
  card: "0.875rem"
spacing:
  toggle-gap: "0.5rem"
  card-gap: "0.75rem"
  card-gap-wide: "1rem"
  choice-gap: "1.25rem"
  edge: "1rem"
  edge-wide: "2rem"
components:
  button-primary:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    typography: "{typography.start}"
    rounded: "{rounded.control}"
    height: "3.25rem"
  button-primary-hover:
    backgroundColor: "{colors.primary-hover}"
  button:
    backgroundColor: "{colors.button}"
    textColor: "{colors.text}"
    typography: "{typography.control}"
    rounded: "{rounded.control}"
    padding: "0.25rem 1.25rem"
    height: "2.75rem"
  button-hover:
    backgroundColor: "{colors.button-hover}"
  button-outside:
    backgroundColor: "{colors.button-outside}"
    textColor: "{colors.text}"
  button-outside-hover:
    backgroundColor: "{colors.button-outside-hover}"
  toggle-chosen:
    backgroundColor: "{colors.chosen}"
    textColor: "{colors.on-chosen}"
    rounded: "{rounded.control}"
  toggle-chosen-hover:
    backgroundColor: "{colors.chosen-hover}"
  drill-tab:
    textColor: "{colors.text-secondary}"
    typography: "{typography.tab}"
    rounded: "{rounded.tab}"
  drill-tab-chosen:
    backgroundColor: "{colors.tab}"
    textColor: "{colors.title}"
  checkbox-chosen:
    backgroundColor: "{colors.chosen}"
    rounded: "{rounded.checkbox}"
    size: "1.375rem"
  card:
    backgroundColor: "{colors.card}"
    rounded: "{rounded.card}"
    padding: "1rem"
---

# Design System: Staff Flashcard

## Overview

**Creative North Star: "Cream sheet music on a walnut stand"**

The page looks like paper on wood: cream cards on a darker cream, walnut for what was chosen, and a tan neck. It is read from arm's length by someone who holds a guitar. So while they play, the notes get the window and everything else is small or gone.

It is flat and quiet. The dark theme is the same page by lamplight, not a different design.

**Key Characteristics:**
- Two drawings do most of the work: the staff and the neck, each on its own card.
- Walnut means chosen. Green means start, or right.
- One text face, Figtree.
- A laptop and a phone get equal care.

## Colors

Warm creams and browns, with green and red kept for what they mean. The tokens have the names of the CSS variables in `web/style.css`. Those that start with `night-` are the values of the same variables in the dark theme, set by `data-theme="night"` on the root element. The first visit follows the system, and after that the player's choice is kept.

### Primary
- **Walnut** (`chosen`): the fill of what was chosen: toggles and checkboxes. Also selected text and the bar of the input level.
- **Walnut ink** (`title`): the chosen drill, what is asked for while playing, the notes that the setup covers, the tuner's marker and the focus ring.

### Secondary
- **Start green** (`primary`): the Start buttons, nothing else.
- **Right green** (`right`): a note that was played right, and a string that is in tune.

### Tertiary
- **Wrong red** (`wrong`): a wrong note and its cross.
- **Error red** (`text-error`): text about a problem, such as an input that cannot be heard.

### Neutral
- **Paper** (`background`, `card`, `edge`): the page, what lies on it, and the thin line beside the panel and above the Start bar.
- **Ink** (`text`, `text-secondary`, `note`, `clef`, `staff-line`): text, quieter text, and the staff.
- **Button cream** (`button`, `button-outside`): see the Surface Rule.
- **Neck** (`board`, `fret`, `string`, `inlay`): the wood. `region` tints the part that is practised. `marker` is a place to play or the root of a scale, `marker-scale` the other notes of the scale.

### Named Rules

**The Green Rule.** Green is only for starting and for what is right. Do not use it to decorate, or for a choice.

**The Walnut Rule.** Walnut fills what was chosen. A button that was not chosen stays cream.

**The Two Signs Rule.** Right and wrong never differ by colour alone: right has a tick, wrong has a cross.

**The Surface Rule.** A button on a card or in the panel is `button`; one that is directly on the background is `button-outside`, which is darker so that it still shows. Containers on the background set `--button` and `--button-hover` to the outside values, so a button itself never asks where it is. Below 64rem there is no panel, so the choices are on the background and get the outside values. In the dark theme both are the same.

**The Both Themes Rule.** A new colour is a variable with a value in both themes. Drawings get their colours from CSS classes, never from JavaScript.

## Typography

**Text:** Figtree (then system-ui, sans-serif), one variable file on the page's own server.
**Notes:** "Music" (`fonts/music.ttf`), only for the clef, note heads and accidentals on the staff.

Figtree is the only text face. Weight and size make the order: 400 for text, 500 for buttons, 600 for headings and what is chosen, 700 for titles.

### Hierarchy

The tokens hold the sizes of the panel and stage. The words that are read while playing change with the layout:

| | One column | Phone on its side | Panel and stage |
|---|---|---|---|
| Title | 1.75rem | 1.375rem | 2.125rem |
| Title of the tuner | 3rem | 2rem | 4rem |
| Detail | 1.25rem | 1.125rem | 1.5rem |
| Advice in practice | 1.0625rem | 0.9375rem | 1.0625rem |
| Advice in the tuner | 1.25rem | 0.9375rem | 1.5rem |
| Names and numbers on the neck | 0.9375rem | 0.9375rem | 1.125rem |

Below 22rem the title is 1.5rem and the detail 1.125rem, so that the longest chord names fit. Numbers that change have figures of equal width (`tabular-nums`).

## Layout

One grid on `main` places everything by named areas, for each of the three screens (`data-screen`: setup, practice, tuner).

- **One column** (the default, up to 64rem): the setup scrolls, with the neck above the staff and Start in a fixed bar at the bottom. While playing, the page is exactly as high as the window: title, staff, neck, then Finish and the input at the bottom. From 40rem the rows of choices get longer and each position button stands on its fret.
- **Phone on its side** (from 40rem wide and below 30rem high): while playing, the staff and the neck are beside each other under one bar.
- **Panel and stage** (from 64rem wide and 30rem high): the setup has a panel of 25rem on the left with the choices, and Start at its foot. The staff is over the neck on the right. While playing the panel is gone, and both cards get the whole width.

The staff takes the height that is left, and its notes are as large as fit. The neck has a set height, except on a phone on its side. Cards are 0.75rem apart, or 1rem on the wide setup. The edge is 1rem, or 2rem with a panel.

The setup shows the main choice of a drill. What the drill can do without is under Options, whose closed line says what is on.

**The Stillness Rule.** Nothing moves while someone plays, except the notes as they are answered. The staff is fitted once, to all notes of the drill. A problem with the input takes the place of the advice instead of a line of its own. Without a panel, that text always has room for two lines; from 64rem it has one, so a message has to fit on it.

## Elevation & Depth

Flat. A card differs from the page by its colour, without a border or a shadow. The chosen drill has the one real shadow (`0 1px 3px` in `tab-shadow`), which lifts it from its track. At the foot of the panel a shadow in the colour of the card fades what scrolls under Start.

A right note has a soft green glow behind it. That is feedback, not depth.

## Shapes

Gently rounded, and rounder the larger the thing: 0.3125rem for a checkbox, 0.5625rem for a button, 0.875rem for a card. The chosen drill (0.4375rem) sits inside its track (0.6875rem) with a gap of 0.25rem. The neck has square corners. Icons are few and drawn as lines: the tick, the cross and the arrow of Options.

## Components

Everything that is pressed is at least 2.75rem high. The focus ring is 3px in `title`, 2px away. What cannot be used now is at 45% opacity. Colours change in 150ms.

### Buttons
- **Start** (`button.primary`): green with cream text. On the setup it is 3.25rem high and as wide as the panel or the phone. From 40rem without a panel it is as wide as its text and stands on the right.
- **Plain:** a cream fill without a border, such as Finish. The input list looks the same.
- **Quiet** (`button.quiet`): text only, with a fill on hover, for Tuner and the theme. More scales is quiet too, in walnut ink.

### Drill tabs
The four drills in one track. The chosen one is a light tab with walnut ink, not a walnut fill.

### Toggles
Grids of plain buttons, 0.5rem apart, for roots, scales, strings, chord types, intervals and positions. A chosen one is walnut with cream text at weight 600. `aria-pressed` holds the state and the style reads it from there.

### Checkboxes
1.375rem, with a 2px border in `fret`. A chosen one is walnut with a cream tick. The whole line with its label can be pressed.

### Cards
One for the staff or the tuner's scale, and one for the neck. No card is ever inside another.

### Input level
A bar of 5.5 by 0.625rem beside the input list, walnut on `button-hover`.

### Staff
Whole notes in `note`, and the next ones to their right at 40% opacity. A right note glows, gets a tick and flies up in green while the next ones move along (400 to 450ms). A wrong note appears in red with a cross. On the setup, dots in walnut ink show the notes that are covered.

### Neck
It lies with the low E at the bottom, and its frets get closer together as on a real one. The tint shows the part that is practised, with the numbers of its frets in bold, and the names of strings that may be played open. Dots show places to play, and roots are larger and darker than the rest of the scale in the light theme, lighter in the dark one.

### Tuner
A line from 50 cents flat to 50 cents sharp, with a green zone in the middle and a round marker that glides in 120ms. In tune, the marker, the name of the string and its place on the neck all turn green.

### Motion
When the screen changes, the cards settle in 220ms. With reduced motion, everything changes at once.

## Do's and Don'ts

### Do:
- **Do** give the notes the window while someone plays.
- **Do** use `button-outside` for what is directly on the background.
- **Do** check a change in both themes and all three layouts.
- **Do** add a tick, a cross or words wherever colour says right or wrong.
- **Do** put what a drill can do without under Options.

### Don't:
- **Don't** use green for anything but starting and what is right.
- **Don't** let text, a message or a new note move the staff or the neck during a session.
- **Don't** add another text face, or set text in "Music".
- **Don't** give cards a shadow or a border.
- **Don't** write colours into the drawings; use the classes of the style sheet.
