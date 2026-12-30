import { drawing, svg } from "./svg.js";

// Staff positions count lines and spaces, from the open low E string.
const BOTTOM_LINE = 7;
const TOP_LINE = 15;
const LOWEST = -1.5; // that has to fit
const HIGHEST = 22.5;

// Glyphs of the music font. Sizes and distances are in staff positions.
const CLEF = "\u{1D11E}";
const WHOLE_NOTE = "\u{1D15D}";
const ACCIDENTALS = { "-1": "\u266D", 0: "\u266E", 1: "\u266F" };
const NOTE_SIZE = 12;
const ACCIDENTAL_SIZE = 9.6;
const CLEF_WIDTH = 9.5;
const NOTE_WIDTH = 3.4;
const ACCIDENTAL_WIDTH = 2.6; // with the gap to the note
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
  showRange(positions) {
    this.#show(() => {
      const left = (CLEF_WIDTH + 3) * this.#unit;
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

  // Notes with two lines of text below each: { note, lines }. Leaves out those
  // at the end that do not fit.
  showLabelled(items) {
    this.#show(() => {
      const left = CLEF_WIDTH * this.#unit;
      const room = this.#width - left;
      const shown = items.slice(0, Math.max(1, Math.floor(room / 104)));
      shown.forEach(({ note, lines }, i) => {
        const x = left + (i + 0.5) * Math.min(room / shown.length, 160);
        this.#root.append(this.#note(note, x));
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
      this.#show(() => this.#drawQueue(state));
      if (continues) {
        this.#animateChange(played);
      }
    }
    const { glow, ghosts } = this.#current;
    glow.style.opacity = state.feedback === "correct" ? state.intensity : 0;
    ghosts.style.opacity = state.feedback === "incorrect" ? 0.55 * state.intensity : 0;
    const names = state.ghosts.map((ghost) => ghost.name).join();
    if (names !== this.#current.ghostNames) {
      this.#current.ghostNames = names;
      const x = this.#noteX();
      ghosts.replaceChildren(...state.ghosts.map((ghost) => this.#note(ghost, x)));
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

  // Where the note to play is: clear of the clef, and not far into a wide staff,
  // so that there is room for the ones after it.
  #noteX() {
    const nearest = CLEF_WIDTH + ACCIDENTAL_WIDTH + NOTE_WIDTH;
    return Math.max(nearest * this.#unit, 0.36 * this.#width);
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
    this.#root.replaceChildren(...lines, clef);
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

  // A whole note, with its ledger lines and accidental.
  #note({ staff, accidental }, x) {
    const group = svg("g", {}, ...this.#ledgerLines(staff, x), this.#head(staff, x));
    if (accidental !== null) {
      group.append(
        svg(
          "text",
          {
            class: "music note",
            x: x - 4.1 * this.#unit,
            y: this.#y(staff) + 0.1 * this.#unit,
            "font-size": ACCIDENTAL_SIZE * this.#unit,
          },
          ACCIDENTALS[accidental],
        ),
      );
    }
    return group;
  }

  #drawQueue({ queue }) {
    const [target, ...upcoming] = queue;
    const x = this.#noteX();
    const glow = svg("g", { class: "glow" });
    const ghosts = svg("g", { class: "ghosts" });
    const group = svg("g", { class: "target" });
    for (const note of target.notes) {
      glow.append(this.#head(note.staff, x, "music"));
      group.append(this.#note(note, x));
    }
    const line = svg("g", { class: "queue" }, glow, ghosts, group);
    upcoming.forEach(({ notes }, i) => {
      const upcomingX = x + (i + 1) * QUEUE_STEP * this.#unit;
      if (upcomingX + NOTE_WIDTH * this.#unit < this.#width) {
        const shown = notes.map((note) => this.#note(note, upcomingX));
        line.append(svg("g", { opacity: UPCOMING_OPACITY }, ...shown));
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
