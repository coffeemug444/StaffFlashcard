import { drawing, svg } from "./svg.js";

const OPEN_WIDTH = 40; // left of the nut: string names, and open strings that are played
const NUMBERS_HEIGHT = 20;
const INLAY_FRETS = [3, 5, 7, 9];
const DOUBLE_INLAY_FRET = 12;
const QUICK_SECONDS = 1;
const SLOW_SECONDS = 5;

// The neck of the guitar, lying down with the low E string at the bottom. It
// stays where it is on every screen, and shows which part of it is practised,
// where to play a note, or how quickly each place was found.
export class Neck {
  #fretboard;
  #redraw;
  #frets = new Set(); // highlighted
  #places = [];

  constructor(container, fretboard) {
    this.#fretboard = fretboard;
    // For what lines up with the frets.
    const columns = Array.from(
      { length: fretboard.frets },
      (_, i) => `${this.#edge(i + 1) - this.#edge(i)}fr`,
    );
    document.documentElement.style.setProperty(
      "--fret-columns",
      `${OPEN_WIDTH}px ${columns.join(" ")}`,
    );
    this.#redraw = drawing(container, (root, width, height) => this.#draw(root, width, height));
  }

  highlight(frets) {
    this.#frets = new Set(frets);
    this.#redraw();
  }

  // Each place is { string, fret }, and has `seconds` if it shows how quickly it
  // was found.
  showPlaces(places) {
    this.#places = places;
    this.#redraw();
  }

  // How far along the drawn part a fret is, from 0 to 1. Frets get closer
  // together, as on a real neck.
  #edge(fret) {
    const distance = (n) => 1 - 2 ** (-n / 12);
    return distance(fret) / distance(this.#fretboard.frets);
  }

  #draw(root, width, height) {
    const { strings, frets } = this.#fretboard;
    const boardHeight = height - NUMBERS_HEIGHT;
    const boardWidth = width - OPEN_WIDTH;
    const gap = boardHeight / strings.length;
    const edge = (fret) => OPEN_WIDTH + boardWidth * this.#edge(fret);
    const middle = (fret) => (fret === 0 ? OPEN_WIDTH - 11 : (edge(fret - 1) + edge(fret)) / 2);
    const stringY = (string) => (strings.length - string - 0.5) * gap;

    const parts = [
      svg("rect", { class: "board", x: OPEN_WIDTH, width: boardWidth, height: boardHeight }),
    ];
    for (const fret of this.#frets) {
      if (fret > 0) {
        parts.push(
          svg("rect", {
            class: "region",
            x: edge(fret - 1),
            width: edge(fret) - edge(fret - 1),
            height: boardHeight,
          }),
        );
      }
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
        const chosen = this.#frets.has(fret) ? "number chosen" : "number";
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
      const chosen = this.#frets.has(0) ? "name chosen" : "name";
      parts.push(svg("text", { class: chosen, x: 7, y }, name));
    });
    for (const { string, fret, seconds } of this.#places) {
      const marker = svg("circle", {
        class: seconds === undefined ? "marker" : "marker timed",
        cx: middle(fret),
        cy: stringY(string),
        r: Math.min(gap * 0.44, 12),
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
