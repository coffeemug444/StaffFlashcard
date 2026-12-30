// Makes an SVG element with attributes and children.
export function svg(tag, attributes = {}, ...children) {
  const element = document.createElementNS("http://www.w3.org/2000/svg", tag);
  for (const [name, value] of Object.entries(attributes)) {
    element.setAttribute(name, value);
  }
  element.append(...children);
  return element;
}

// Fills an element with a drawing of its own size in pixels, and draws it anew
// whenever that size changes. `draw` is given the drawing, its width and height.
export function drawing(container, draw) {
  const root = svg("svg", { "aria-hidden": "true" });
  container.replaceChildren(root);
  const redraw = () => {
    const { clientWidth: width, clientHeight: height } = container;
    if (width > 0 && height > 0) {
      root.setAttribute("viewBox", `0 0 ${width} ${height}`);
      draw(root, width, height);
    }
  };
  new ResizeObserver(redraw).observe(container);
  return redraw;
}
