import { drawing, svg } from "./svg.js";

const REACH = 50; // cents, to each side
const TICK = 10;
const MARGIN = 28; // left and right, for the marker at an end
const TICK_HEIGHT = 22;

// The scale that shows how far a string is out of tune. It takes the place of
// the staff.
export class TuningScale {
  #redraw;
  #tuning = null;
  #marker = null;
  #width = 0;

  constructor(container, inTuneCents) {
    this.#redraw = drawing(container, (root, width, height) => {
      this.#width = width;
      this.#draw(root, height / 2, inTuneCents);
    });
  }

  // What Practice.tune() returned: { cents, inTune }, or null.
  show(tuning) {
    this.#tuning = tuning;
    if (this.#marker) {
      this.#place();
    } else {
      this.#redraw();
    }
  }

  #x(cents) {
    const shown = Math.max(-REACH, Math.min(REACH, cents));
    return this.#width / 2 + (shown / REACH) * (this.#width / 2 - MARGIN);
  }

  // The style sheet makes it glide there.
  #place() {
    this.#marker.classList.toggle("silent", this.#tuning === null);
    if (this.#tuning) {
      this.#marker.style.transform = `translateX(${this.#x(this.#tuning.cents)}px)`;
    }
  }

  #draw(root, y, inTuneCents) {
    const parts = [
      svg("rect", {
        class: "in-tune-zone",
        x: this.#x(-inTuneCents),
        y: y - 2 * TICK_HEIGHT,
        width: this.#x(inTuneCents) - this.#x(-inTuneCents),
        height: 4 * TICK_HEIGHT,
      }),
      svg("rect", {
        class: "line",
        x: this.#x(-REACH),
        y: y - 1,
        width: this.#x(REACH) - this.#x(-REACH),
        height: 2,
      }),
    ];
    for (let cents = -REACH; cents <= REACH; cents += TICK) {
      const height = cents === 0 ? 4 * TICK_HEIGHT : TICK_HEIGHT;
      const x = this.#x(cents) - 1;
      parts.push(svg("rect", { class: "line", x, y: y - height / 2, width: 2, height }));
    }
    const label = (cents, text, anchor) =>
      svg(
        "text",
        { class: "scale-end", x: this.#x(cents), y: y + 2.8 * TICK_HEIGHT, "text-anchor": anchor },
        text,
      );
    parts.push(label(-REACH, `${REACH} cents flat`, "start"));
    parts.push(label(REACH, `${REACH} cents sharp`, "end"));

    this.#marker = svg("circle", { class: "tuning-marker", cy: y, r: 14 });
    root.replaceChildren(...parts, this.#marker);
    this.#place();
  }
}
