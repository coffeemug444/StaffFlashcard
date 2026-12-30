import { drawing, svg } from "./svg.js";

// Left of the nut: string names, and open strings that are played.
const OPEN_WIDTH = 58;
const NARROW_OPEN_WIDTH = 46; // where the whole neck is narrower than
const NARROW = 480;
const NUMBERS_HEIGHT = 28;
const LARGEST_MARKER = 17; // its radius
const INLAY_FRETS = [3, 5, 7, 9];
const DOUBLE_INLAY_FRET = 12;

const isIn = (numbers, number) => numbers === null || numbers.includes(number);

// The neck of the guitar, lying down with the low E string at the bottom. It
// shows which part of it is practised, where to play a note, or which string is
// tuned.
export class Neck {
  #strings; // their names, from the low E
  #frets; // how many
  #redraw;
  #part = null; // highlighted
  #places = [];

  constructor(container, { strings, frets }) {
    this.#strings = strings;
    this.#frets = frets;
    this.#redraw = drawing(container, (root, width, height) => this.#draw(root, width, height));
  }

  // Highlights a part: { frets, strings }, where null stands for all of them, or
  // nothing if the part itself is null.
  highlight(part) {
    this.#part = part;
    this.#redraw();
  }

  // Each place is { string, fret }, with `root` if it belongs to a scale: whether
  // it is the root.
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

  // For what lines up with the frets.
  #setColumns(openWidth) {
    const columns = Array.from(
      { length: this.#frets },
      (_, i) => `${this.#edge(i + 1) - this.#edge(i)}fr`,
    );
    document.documentElement.style.setProperty(
      "--fret-columns",
      `${openWidth}px ${columns.join(" ")}`,
    );
  }

  #draw(root, width, height) {
    const strings = this.#strings;
    const frets = this.#frets;
    const boardHeight = height - NUMBERS_HEIGHT;
    const openWidth = width < NARROW ? NARROW_OPEN_WIDTH : OPEN_WIDTH;
    const boardWidth = width - openWidth;
    this.#setColumns(openWidth);
    const gap = boardHeight / strings.length;
    const edge = (fret) => openWidth + boardWidth * this.#edge(fret);
    const largest = Math.min(gap * 0.44, openWidth * 0.29, LARGEST_MARKER);
    const middle = (fret) =>
      fret === 0 ? openWidth - largest - 5 : (edge(fret - 1) + edge(fret)) / 2;
    const stringY = (string) => (strings.length - string - 0.5) * gap;

    const parts = [
      svg("rect", { class: "board", x: openWidth, width: boardWidth, height: boardHeight }),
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
      svg("circle", { class: "inlay", cx: middle(fret), cy: y, r: gap * 0.2 });
    parts.push(...INLAY_FRETS.map((fret) => inlay(fret, boardHeight / 2)));
    parts.push(inlay(DOUBLE_INLAY_FRET, boardHeight / 2 - gap));
    parts.push(inlay(DOUBLE_INLAY_FRET, boardHeight / 2 + gap));

    for (let fret = 0; fret <= frets; ++fret) {
      const thickness = fret === 0 ? 6 : 2;
      const x = Math.min(edge(fret), width - thickness / 2) - thickness / 2;
      parts.push(svg("rect", { class: fret === 0 ? "nut" : "fret", x, width: thickness, height: boardHeight }));
      if (fret > 0) {
        const chosen = this.#part?.frets?.includes(fret) ? "number chosen" : "number";
        parts.push(svg("text", { class: chosen, x: middle(fret), y: height - 6 }, String(fret)));
      }
    }
    strings.forEach((name, string) => {
      const y = stringY(string);
      const thickness = 2.6 - 0.3 * string;
      parts.push(
        svg("rect", {
          class: "string",
          x: openWidth,
          y: y - thickness / 2,
          width: boardWidth,
          height: thickness,
        }),
      );
      // Its name stands for the open string.
      const open = this.#part && isIn(this.#part.frets, 0) && isIn(this.#part.strings, string);
      const chosen = open ? "name chosen" : "name";
      parts.push(svg("text", { class: chosen, x: 0, y }, name));
    });
    for (const { string, fret, root: isRoot } of this.#places) {
      const isSmall = isRoot === false;
      parts.push(
        svg("circle", {
          class: isSmall ? "marker scale" : "marker",
          cx: middle(fret),
          cy: stringY(string),
          r: largest * (isSmall ? 0.68 : 1),
        }),
      );
    }
    root.replaceChildren(...parts);
  }
}
