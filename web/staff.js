import { drawing, svg } from "./svg.js";

// Staff positions count lines and spaces, from the open low E string.
const BOTTOM_LINE = 7;
const TOP_LINE = 15;
// From the lowest to the highest that has to fit: every note there is on the setup,
// and at least the clef while playing.
const EVERYTHING = [-1.5, 24];
const CLEF_RANGE = [4, 17];
const MARGIN = 1.4; // around the notes of a drill
const LARGEST_UNIT = 32; // pixels
const LABEL_HEIGHT = 36; // pixels, above the staff

// Glyphs of the music font. Sizes and distances are in staff positions.
const CLEF = "\u{1D11E}";
const WHOLE_NOTE = "\u{1D15D}";
const ACCIDENTALS = { "-1": "\u266D", 0: "\u266E", 1: "\u266F" };
const NOTE_SIZE = 12;
const ACCIDENTAL_SIZE = 9.6;
const CLEF_WIDTH = 6.2; // with the gap to what follows
const NOTE_WIDTH = 3.4;
const ACCIDENTAL_WIDTH = 2.6; // with the gap to the note
const CHORD_LEFT = 8.4; // room for the columns of accidentals of a chord
const ASIDE = 3.1; // how far a head is moved beside another one
const COLUMN_STEP = 1.95; // from one column of accidentals to the next
const SIGNATURE_STEP = 1.45; // from one sign of the key signature to the next
const QUEUE_STEP = 6.4; // from one note of the queue to the next
const MARK_DISTANCE = 2.9; // from the heads to the tick or the cross beside them

const UPCOMING_OPACITY = 0.4;
const ARRIVAL = { duration: 400, easing: "cubic-bezier(0.2, 0.7, 0.3, 1)" };
const DEPARTURE = { duration: 450, easing: "ease-in" };

// The staff of the setup and the practice. It shows which notes a drill covers, or
// the notes to play, as large as they fit.
export class Staff {
  #redraw;
  #content = () => {}; // draws what is on the staff
  #root = null;
  #unit = 0; // the pixels from one staff position to the next
  #width = 0;
  #bottom = 0; // the y of staff position 0
  #key = null; // the key signature
  #range = EVERYTHING;
  #top = 0; // pixels that are kept free for labels
  // While notes are played:
  #number = 0;
  #current = null; // the parts of the target that react

  constructor(container) {
    this.#redraw = drawing(container, (root, width, height) => {
      this.#root = root;
      this.#fit(width, height);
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

  // Fits the staff to a drill that covers these positions, and whose notes may be
  // labelled. It keeps that size until endSession(), so that nothing jumps while
  // someone plays.
  startSession(positions, hasLabels) {
    this.endSession();
    this.#top = hasLabels ? LABEL_HEIGHT : 0;
    this.#range = [
      Math.min(CLEF_RANGE[0], ...positions.map((position) => position - MARGIN)),
      Math.max(CLEF_RANGE[1], ...positions.map((position) => position + MARGIN)),
    ];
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
    const { glow, ticks, ghosts } = this.#current;
    for (const marks of [glow, ticks]) {
      [...marks.children].forEach((mark, i) => {
        mark.style.opacity = state.heard[i] ? state.intensity : 0;
      });
    }
    ghosts.style.opacity = state.intensity;
    const names = state.ghosts.map((ghost) => ghost.name).join();
    if (names !== this.#current.ghostNames) {
      this.#current.ghostNames = names;
      const target = state.queue[0].notes;
      ghosts.replaceChildren(...this.#wrongNotes(state.ghosts, target, this.#noteX(state)));
    }
  }

  // The next session starts anew.
  endSession() {
    this.#number = 0;
    this.#current = null;
    this.#range = EVERYTHING;
    this.#top = 0;
  }

  #show(content) {
    this.#content = content;
    this.#redraw();
  }

  // Decides the size: what the height allows, but on a narrow screen no more than
  // leaves room for the notes beside the key signature.
  #fit(width, height) {
    const [lowest, highest] = this.#range;
    const signs = this.#key?.staff.length ?? 0;
    const beforeNote = Math.max(CHORD_LEFT, ACCIDENTAL_WIDTH + NOTE_WIDTH + QUEUE_STEP);
    const across = CLEF_WIDTH + signs * SIGNATURE_STEP + beforeNote + NOTE_WIDTH + 0.2;
    const unit = Math.min((height - this.#top) / (highest - lowest), width / across, LARGEST_UNIT);
    this.#width = width;
    this.#unit = unit;
    this.#bottom = (height + this.#top + (highest + lowest) * unit) / 2;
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
    const left = readsAhead ? ACCIDENTAL_WIDTH + NOTE_WIDTH : CHORD_LEFT;
    return Math.max(
      this.#clearX() + left * this.#unit,
      (readsAhead ? 0.36 : 0.5) * this.#width,
    );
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
        x: 8.1 * this.#unit, // the glyph is left of its origin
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

  // Where the ticks and crosses are: clear of every head, also of those moved aside.
  #marksX(notes, x) {
    return this.#headX({ aside: notes.some(({ aside }) => aside) }, x) + MARK_DISTANCE * this.#unit;
  }

  // A tick or a cross beside a note, so that right and wrong differ by more than
  // their colour.
  #mark(shape, staff, x) {
    const size = 0.55 * this.#unit; // so that those of a second do not touch
    const shapes = {
      tick: `M${-size} 0L${-0.25 * size} ${0.8 * size}L${size} ${-0.8 * size}`,
      cross: `M${-size} ${-size}L${size} ${size}M${size} ${-size}L${-size} ${size}`,
    };
    return svg("path", {
      class: "mark",
      d: shapes[shape],
      transform: `translate(${x} ${this.#y(staff)})`,
      "stroke-width": 0.3 * this.#unit,
    });
  }

  // The wrong notes, each with a cross. Of a note beyond the edge there is only the
  // cross, at the edge.
  #wrongNotes(notes, target, x) {
    const [lowest, highest] = this.#range;
    const isInside = ({ staff }) => staff > lowest && staff < highest;
    const marksX = this.#marksX([...notes, ...target], x);
    const crosses = notes.map(({ staff }) =>
      this.#mark("cross", Math.max(lowest + 1, Math.min(highest - 1, staff)), marksX),
    );
    return [this.#notes(notes.filter(isInside), x), ...crosses];
  }

  #drawQueue(state) {
    const [target, ...upcoming] = state.queue;
    const severalLabels = upcoming.some(({ label }) => label !== target.label);
    const x = this.#noteX(state);
    const glow = svg("g", { class: "glow" });
    const ghosts = svg("g", { class: "ghosts" });
    const group = svg("g", { class: "target" }, this.#notes(target.notes, x));
    const ticks = svg("g", { class: "ticks" });
    for (const note of target.notes) {
      glow.append(this.#head(note.staff, this.#headX(note, x), "music"));
      ticks.append(this.#mark("tick", note.staff, this.#marksX(target.notes, x)));
    }
    const line = svg("g", { class: "queue" }, glow, ghosts, group, ticks);
    upcoming.forEach(({ notes, label }, i) => {
      const upcomingX = x + (i + 1) * QUEUE_STEP * this.#unit;
      if (upcomingX + NOTE_WIDTH * this.#unit < this.#width) {
        line.append(svg("g", { opacity: UPCOMING_OPACITY }, this.#notes(notes, upcomingX)));
        if (severalLabels) {
          line.append(svg("text", { class: "label", x: upcomingX, y: 22 }, label));
        }
      }
    });
    this.#root.append(line);
    this.#current = { line, group, glow, ticks, ghosts, ghostNames: "" };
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
