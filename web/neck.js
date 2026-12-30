import { drawing, svg } from "./svg.js";

const OPEN_WIDTH = 40; // left of the nut: string names, and open strings that are played
const NUMBERS_HEIGHT = 20;
const INLAY_FRETS = [3, 5, 7, 9];
const DOUBLE_INLAY_FRET = 12;
const QUICK_SECONDS = 1;
const SLOW_SECONDS = 5;

const isIn = (numbers, number) => numbers === null || numbers.includes(number);

// The neck of the guitar, lying down with the low E string at the bottom. It
// stays where it is on every screen, and shows which part of it is practised,
// where to play a note, or how quickly each place was found.
export class Neck {
  #strings; // their names, from the low E
  #frets; // how many
  #redraw;
  #part = null; // highlighted
  #places = [];

  constructor(container, { strings, frets }) {
    this.#strings = strings;
    this.#frets = frets;
    // For what lines up with the frets.
    const columns = Array.from(
      { length: frets },
      (_, i) => `${this.#edge(i + 1) - this.#edge(i)}fr`,
    );
    document.documentElement.style.setProperty(
      "--fret-columns",
      `${OPEN_WIDTH}px ${columns.join(" ")}`,
    );
    this.#redraw = drawing(container, (root, width, height) => this.#draw(root, width, height));
  }

  // Highlights a part: { frets, strings }, where null stands for all of them, or
  // nothing if the part itself is null.
  highlight(part) {
    this.#part = part;
    this.#redraw();
  }

  // Each place is { string, fret }, with `seconds` if it shows how quickly it
  // was found, or `root` if it belongs to a scale: whether it is the root.
  showPlaces(places) {
    this.#places = places;
    this.#redraw();
  }

  // How far along the drawn part a fret is, from 0 to 1. Frets get closer
  // together, as on a real neck.
  #edge(fret) {
    const distance = (n) => 1 - 2 ** (-n / 12);
    return distance(fret) / distance(this.#frets);
  }

  #draw(root, width, height) {
    const strings = this.#strings;
    const frets = this.#frets;
    const boardHeight = height - NUMBERS_HEIGHT;
    const boardWidth = width - OPEN_WIDTH;
    const gap = boardHeight / strings.length;
    const edge = (fret) => OPEN_WIDTH + boardWidth * this.#edge(fret);
    const middle = (fret) => (fret === 0 ? OPEN_WIDTH - 11 : (edge(fret - 1) + edge(fret)) / 2);
    const stringY = (string) => (strings.length - string - 0.5) * gap;

    const parts = [
      svg("rect", { class: "board", x: OPEN_WIDTH, width: boardWidth, height: boardHeight }),
    ];
    for (let fret = 1; this.#part && fret <= frets; ++fret) {
      if (!isIn(this.#part.frets, fret)) {
        continue;
      }
      strings.forEach((_, string) => {
        if (isIn(this.#part.strings, string)) {
          parts.push(
            svg("rect", {
              class: "region",
              x: edge(fret - 1),
              y: stringY(string) - gap / 2,
              width: edge(fret) - edge(fret - 1),
              height: gap,
            }),
          );
        }
      });
    }
    const inlay = (fret, y) =>
      svg("circle", { class: "inlay", cx: middle(fret), cy: y, r: gap * 0.27 });
    parts.push(...INLAY_FRETS.map((fret) => inlay(fret, boardHeight / 2)));
    parts.push(inlay(DOUBLE_INLAY_FRET, boardHeight / 2 - gap));
    parts.push(inlay(DOUBLE_INLAY_FRET, boardHeight / 2 + gap));

    for (let fret = 0; fret <= frets; ++fret) {
      const thickness = fret === 0 ? 5 : 2;
      const x = Math.min(edge(fret), width - thickness / 2) - thickness / 2;
      parts.push(svg("rect", { class: "fret", x, width: thickness, height: boardHeight }));
      if (fret > 0) {
        const chosen = this.#part?.frets?.includes(fret) ? "number chosen" : "number";
        parts.push(svg("text", { class: chosen, x: middle(fret), y: height - 4 }, String(fret)));
      }
    }
    strings.forEach((name, string) => {
      const y = stringY(string);
      const thickness = 2.6 - 0.3 * string;
      parts.push(
        svg("rect", {
          class: "string",
          x: OPEN_WIDTH,
          y: y - thickness / 2,
          width: boardWidth,
          height: thickness,
        }),
      );
      // Its name stands for the open string.
      const open = this.#part && isIn(this.#part.frets, 0) && isIn(this.#part.strings, string);
      const chosen = open ? "name chosen" : "name";
      parts.push(svg("text", { class: chosen, x: 7, y }, name));
    });
    for (const { string, fret, seconds, root } of this.#places) {
      const kind = seconds !== undefined ? "timed" : root === false ? "scale" : "";
      const marker = svg("circle", {
        class: `marker ${kind}`,
        cx: middle(fret),
        cy: stringY(string),
        r: Math.min(gap * 0.44, 12) * (kind === "scale" ? 0.7 : 1),
      });
      if (seconds !== undefined) {
        marker.style.fill = heatColor(seconds);
      }
      parts.push(marker);
    }
    root.replaceChildren(...parts);
  }
}

export function heatColor(seconds) {
  const heat = (seconds - QUICK_SECONDS) / (SLOW_SECONDS - QUICK_SECONDS);
  const percent = 100 * Math.max(0, Math.min(1, heat));
  return `color-mix(in srgb, var(--heat-slow) ${percent}%, var(--heat-fast))`;
}
