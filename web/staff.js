import { drawing, svg } from "./svg.js";

// Staff positions count lines and spaces, from the open low E string.
const BOTTOM_LINE = 7;
const TOP_LINE = 15;
const LOWEST = -1.5; // that has to fit
const HIGHEST = 24;

// Glyphs of the music font. Sizes and distances are in staff positions.
const CLEF = "\u{1D11E}";
const WHOLE_NOTE = "\u{1D15D}";
const ACCIDENTALS = { "-1": "\u266D", 0: "\u266E", 1: "\u266F" };
const NOTE_SIZE = 12;
const ACCIDENTAL_SIZE = 9.6;
const CLEF_WIDTH = 9.5;
const NOTE_WIDTH = 3.4;
const ACCIDENTAL_WIDTH = 2.6; // with the gap to the note
const ASIDE = 3.1; // how far a head is moved beside another one
const COLUMN_STEP = 1.95; // from one column of accidentals to the next
const SIGNATURE_STEP = 1.45; // from one sign of the key signature to the next
const QUEUE_STEP = 7; // from one note of the queue to the next
const LABEL_HEIGHT = 44; // in pixels, for two lines of text

const UPCOMING_OPACITY = 0.4;
const ARRIVAL = { duration: 400, easing: "cubic-bezier(0.2, 0.7, 0.3, 1)" };
const DEPARTURE = { duration: 450, easing: "ease-in" };

// The staff at the top of every screen. It shows which notes a drill covers, the
// notes to play, or how some of them went.
export class Staff {
  #redraw;
  #content = () => {}; // draws what is on the staff
  #root = null;
  #unit = 0; // the pixels from one staff position to the next
  #width = 0;
  #bottom = 0; // the y of staff position 0
  #labelled = false;
  #key = null; // the key signature
  // While notes are played:
  #number = 0;
  #current = null; // the parts of the target that react

  constructor(container) {
    this.#redraw = drawing(container, (root, width, height) => {
      const space = this.#labelled ? height - LABEL_HEIGHT : height;
      this.#root = root;
      this.#width = width;
      this.#unit = space / (HIGHEST - LOWEST);
      this.#bottom = space + LOWEST * this.#unit;
      this.#drawStaff();
      this.#content();
    });
  }

  // Staff positions, as a run of small notes.
  showRange(positions, key) {
    this.#key = key;
    this.#show(() => {
      const left = this.#clearX() + 2 * this.#unit;
      const room = this.#width - left - 2 * this.#unit;
      const step = Math.min(room / Math.max(positions.length - 1, 1), 3.2 * this.#unit);
      positions.forEach((position, i) => {
        const x = left + i * step;
        const radius = Math.min(0.85 * this.#unit, 0.7 * step);
        this.#root.append(
          svg("g", { class: "covered" }, ...this.#ledgerLines(position, x, 1.6 * radius)),
          svg("circle", { class: "covered", cx: x, cy: this.#y(position), r: radius }),
        );
      });
    });
  }

  // Notes with two lines of text below: { notes, lines }. Leaves out those at the
  // end that do not fit. Keeps the key signature that was shown last.
  showLabelled(items) {
    this.#show(() => {
      const left = this.#clearX();
      const room = this.#width - left;
      const shown = items.slice(0, Math.max(1, Math.floor(room / 104)));
      shown.forEach(({ notes, lines }, i) => {
        const x = left + (i + 0.5) * Math.min(room / shown.length, 160);
        this.#root.append(this.#notes(notes, x));
        lines.forEach((line, row) => {
          const y = this.#root.viewBox.baseVal.height - 26 + 20 * row;
          this.#root.append(
            svg("text", { class: row === 0 ? "label" : "label detail", x, y }, line),
          );
        });
      });
    }, true);
  }

  // The state of a running session. Call it for every frame.
  showSession(state) {
    if (state.number !== this.#number) {
      const continues = this.#number !== 0;
      const played = continues ? this.#current?.group : null;
      this.#number = state.number;
      this.#key = state.key;
      this.#show(() => this.#drawQueue(state));
      if (continues) {
        this.#animateChange(played);
      }
    }
    const { glow, ghosts } = this.#current;
    [...glow.children].forEach((head, i) => {
      head.style.opacity = state.heard[i] ? state.intensity : 0;
    });
    ghosts.style.opacity = 0.55 * state.intensity;
    const names = state.ghosts.map((ghost) => ghost.name).join();
    if (names !== this.#current.ghostNames) {
      this.#current.ghostNames = names;
      ghosts.replaceChildren(this.#notes(state.ghosts, this.#noteX(state)));
    }
  }

  // The next session starts anew.
  endSession() {
    this.#number = 0;
    this.#current = null;
  }

  #show(content, labelled = false) {
    this.#content = content;
    this.#labelled = labelled;
    this.#redraw();
  }

  #y(position) {
    return this.#bottom - position * this.#unit;
  }

  // The end of the clef and the key signature.
  #clearX() {
    const signs = this.#key?.staff.length ?? 0;
    return (CLEF_WIDTH + signs * SIGNATURE_STEP) * this.#unit;
  }

  // Where the notes to play are: clear of the key signature, and not far into a
  // wide staff if others come after them.
  #noteX({ readsAhead }) {
    const nearest = this.#clearX() + (ACCIDENTAL_WIDTH + NOTE_WIDTH) * this.#unit;
    return Math.max(nearest, (readsAhead ? 0.36 : 0.5) * this.#width);
  }

  #drawStaff() {
    const lines = [];
    for (let position = BOTTOM_LINE; position <= TOP_LINE; position += 2) {
      lines.push(this.#line(position, 0, this.#width));
    }
    const clef = svg(
      "text",
      {
        class: "music clef",
        x: (CLEF_WIDTH - 0.6) * this.#unit, // the glyph is left of its origin
        y: this.#y(BOTTOM_LINE + 0.3),
        "font-size": NOTE_SIZE * this.#unit,
      },
      CLEF,
    );
    const signs = (this.#key?.staff ?? []).map((position, i) => {
      const x = (CLEF_WIDTH + i * SIGNATURE_STEP) * this.#unit;
      return this.#accidental(this.#key.accidental, position, x, "music clef");
    });
    this.#root.replaceChildren(...lines, clef, ...signs);
  }

  #line(position, left, right) {
    const thickness = Math.max(1, 0.14 * this.#unit);
    return svg("rect", {
      class: "line",
      x: left,
      y: this.#y(position) - thickness / 2,
      width: right - left,
      height: thickness,
    });
  }

  #ledgerLines(position, x, reach = 2.7 * this.#unit) {
    const lines = [];
    for (let line = BOTTOM_LINE - 2; line >= position; line -= 2) {
      lines.push(this.#line(line, x - reach, x + reach));
    }
    for (let line = TOP_LINE + 2; line <= position; line += 2) {
      lines.push(this.#line(line, x - reach, x + reach));
    }
    return lines;
  }

  #head(position, x, className = "music note") {
    const size = NOTE_SIZE * this.#unit;
    // From the glyph's origin to the middle of the head.
    const attributes = { x: x - 0.1735 * size, y: this.#y(position) - 0.1125 * size };
    return svg("text", { class: className, "font-size": size, ...attributes }, WHOLE_NOTE);
  }

  #accidental(modifier, position, x, className = "music note") {
    const attributes = { x, y: this.#y(position) + 0.1 * this.#unit };
    return svg(
      "text",
      { class: className, "font-size": ACCIDENTAL_SIZE * this.#unit, ...attributes },
      ACCIDENTALS[modifier],
    );
  }

  // Where a head is that may be moved aside.
  #headX({ aside }, x) {
    return x + (aside ? ASIDE * this.#unit : 0);
  }

  // Whole notes that are played together, with ledger lines and accidentals.
  #notes(notes, x) {
    const group = svg("g");
    if (notes.length === 0) {
      return group;
    }
    // Drawn once each, for the lowest and the highest note.
    const staffs = notes.map(({ staff }) => staff);
    const ledger = new Set([Math.min(...staffs), Math.max(...staffs)]);
    for (const staff of ledger) {
      group.append(...this.#ledgerLines(staff, x));
    }
    for (const note of notes) {
      group.append(this.#head(note.staff, this.#headX(note, x)));
      if (note.accidental !== null) {
        const left = 4.1 + note.column * COLUMN_STEP;
        group.append(this.#accidental(note.accidental, note.staff, x - left * this.#unit));
      }
    }
    return group;
  }

  #drawQueue(state) {
    const [target, ...upcoming] = state.queue;
    const severalLabels = upcoming.some(({ label }) => label !== target.label);
    const x = this.#noteX(state);
    const glow = svg("g", { class: "glow" });
    const ghosts = svg("g", { class: "ghosts" });
    const group = svg("g", { class: "target" }, this.#notes(target.notes, x));
    for (const note of target.notes) {
      glow.append(this.#head(note.staff, this.#headX(note, x), "music"));
    }
    const line = svg("g", { class: "queue" }, glow, ghosts, group);
    upcoming.forEach(({ notes, label }, i) => {
      const upcomingX = x + (i + 1) * QUEUE_STEP * this.#unit;
      if (upcomingX + NOTE_WIDTH * this.#unit < this.#width) {
        line.append(svg("g", { opacity: UPCOMING_OPACITY }, this.#notes(notes, upcomingX)));
        if (severalLabels) {
          line.append(svg("text", { class: "label from", x: upcomingX, y: 14 }, label));
        }
      }
    });
    this.#root.append(line);
    this.#current = { line, group, glow, ghosts, ghostNames: "" };
  }

  // The played note flies off, and the queue moves up.
  #animateChange(played) {
    if (matchMedia("(prefers-reduced-motion: reduce)").matches) {
      return;
    }
    const { line, group } = this.#current;
    line.animate(
      [{ transform: `translateX(${QUEUE_STEP * this.#unit}px)` }, { transform: "none" }],
      ARRIVAL,
    );
    group.animate([{ opacity: UPCOMING_OPACITY }, { opacity: 1 }], ARRIVAL);
    if (played) {
      played.classList.add("played");
      this.#root.append(played);
      played.animate(
        [
          { transform: "none", opacity: 1 },
          { transform: "scale(1.25)", opacity: 0.9, offset: 0.25 },
          { transform: `translateY(${-9 * this.#unit}px)`, opacity: 0 },
        ],
        DEPARTURE,
      ).onfinish = () => played.remove();
    }
  }
}
