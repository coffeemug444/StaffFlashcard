import createFlashcard from "./flashcard.js";
import { listInputs, openMicrophone } from "./microphone.js";
import { Neck } from "./neck.js";
import { Staff } from "./staff.js";
import { TuningScale } from "./tuner.js";

const STORAGE_KEY = "staff_flashcard";
const INPUT_KEY = "staff_flashcard_input"; // the name of the input used last
const QUIETEST = -60; // dB, the lower end of the level meter
const SILENCE = -55; // dB; a guitar that is played is louder
const SILENCE_SECONDS = 8;

// The drills: how to choose one, and what is missing until it can start.
const DRILLS = {
  scales: {
    name: "Scales",
    text: "Pick a root and a scale. You will be asked for its notes, all over the neck.",
    missing: "Pick a root and a scale to start.",
  },
  positions: {
    name: "Positions",
    text: "Pick one or more positions on the neck. You will be asked for the notes within these frets.",
    missing: "Pick a position to start.",
  },
  strings: {
    name: "Strings",
    text: "Pick one or more strings. You will be asked for the notes along them.",
    textWithIntervals:
      "Pick one or more strings. You will be asked for two notes together, the lower one on these strings.",
    missing: "Pick a string to start.",
  },
  chords: {
    name: "Chords",
    text: "Pick chord types, and positions on the neck. You will be asked for these chords on every root.",
    missing: "Pick a chord type and a position to start.",
  },
};
const INSTRUCTIONS = {
  note: "Play the note on the staff.",
  chord: "Play the chord on the staff.",
  interval: "Play both notes together.",
};
// Which of the choices are lists of toggles, of which any number can be on.
const LISTS = ["positions", "chordPositions", "strings", "intervals", "qualities"];
const CHECKBOXES = ["sharps", "flats", "topThree", "hint"];
const TUNER_TEXT = "Play one open string at a time, in standard tuning.";

const element = (id) => document.getElementById(id);
const main = document.querySelector("main");

const flashcard = await createFlashcard();
const saved = localStorage.getItem(STORAGE_KEY);
const practice = new flashcard.Practice(saved ?? "");
if (saved === null && matchMedia("(prefers-color-scheme: light)").matches) {
  practice.setTheme("paper");
}

const catalogue = flashcard.catalogue();
await document.fonts.load('1em "Music"', "\u{1D11E}"); // or the first notes are boxes
const neck = new Neck(element("neck"), catalogue);
const staff = new Staff(element("staff"));
const tuningScale = new TuningScale(element("tuning"), catalogue.inTuneCents);
const stringNames = catalogue.strings.map((name, i) =>
  i === 0 ? "Low E string" : i === catalogue.strings.length - 1 ? "High e string" : `${name} string`,
);

let microphone = null;
let isOpening = false; // the microphone, which can take as long as the player's answer
let lastSound = 0; // when something was heard that is loud enough
let revealed = ""; // the places the neck shows, as text
let shownNumber = 0; // of the target that the words and the neck are about
let tuning = null; // what Practice.tune() returned last
let tunedString = null; // that the neck shows

function save() {
  try {
    localStorage.setItem(STORAGE_KEY, practice.saved());
  } catch {
    // Storage is full or not allowed: practising works without it.
  }
}

// On the setup, beside Start.
function showMessage(text, isError = false) {
  setText("message", text);
  element("message").classList.toggle("error", isError);
}

// While playing. A problem with the input takes the place of the advice.
function showAdvice(advice) {
  setText("advice", advice);
  setText("problem", inputProblem(performance.now()));
}

function setText(id, text) {
  if (element(id).textContent !== text) {
    element(id).textContent = text;
  }
}

function showScreen(name, back = "") {
  main.dataset.screen = name;
  main.removeAttribute("data-in-tune");
  for (const id of ["title", "detail", "advice", "problem"]) {
    element(id).textContent = "";
  }
  element("back").textContent = back;
  scrollTo(0, 0);
}

const plural = (count, word) => `${count} ${word}${count === 1 ? "" : "s"}`;
const list = new Intl.ListFormat("en-GB");

// Setup

function showSetup() {
  showScreen("setup");
  showChoices();
}

function press(container, isPressed, isAvailable = () => true, isShown = () => true) {
  [...container.children].forEach((button, i) => {
    button.setAttribute("aria-pressed", isPressed(i));
    button.disabled = !isAvailable(i);
    button.hidden = !isShown(i);
  });
}

function showChoices() {
  const choices = practice.choices();
  const { available, advanced } = choices;
  const { text, textWithIntervals, missing } = DRILLS[choices.drill];
  const hasIntervals = choices.drill === "strings" && choices.intervals.includes(true);
  setText("text", hasIntervals ? textWithIntervals : text);
  press(element("drills"), (i) => Object.keys(DRILLS)[i] === choices.drill);
  for (const part of document.querySelectorAll("[data-drills]")) {
    part.hidden = !part.dataset.drills.split(" ").includes(choices.drill);
  }

  press(element("root"), (i) => i === choices.root);
  const showsScale = (i) => advanced || i < catalogue.basicScales;
  press(element("scale"), (i) => i === choices.scale, undefined, showsScale);
  for (const name of LISTS) {
    const isAvailable = (i) => available[name]?.[i] ?? true;
    const isShown = (i) => name !== "qualities" || advanced || i < catalogue.basicQualities;
    press(element(name), (i) => choices[name][i], isAvailable, isShown);
  }
  for (const name of CHECKBOXES) {
    element(name).checked = choices[name];
  }
  const kind = choices.drill === "chords" ? "chord types" : "scales";
  element("advanced").textContent = `${advanced ? "Fewer" : "More"} ${kind}`;
  setText("chosen-options", chosenOptions(choices));

  const { count, unit, staff: positions, key, part, places } = practice.preview();
  staff.showRange(positions, key);
  neck.highlight(part);
  neck.showPlaces(places);
  setText("covers", covered(choices));
  setText("count", count > 0 ? plural(count, unit) : "");
  element("go").disabled = count === 0;
  // The highest string has none above it for a second note.
  showMessage(count > 0 ? "" : hasIntervals ? "Pick a string for the lower note." : missing);
}

// The labels of those that are chosen from a list.
const chosen = (labels, choices) => labels.filter((_, i) => choices[i]);
const chosenIntervals = ({ intervals }) =>
  chosen(catalogue.intervals.map(({ label }) => label), intervals);

// What was chosen, in short.
function covered(choices) {
  const named = (word, labels) =>
    labels.length === 0 ? "" : `${word}${labels.length === 1 ? "" : "s"} ${list.format(labels)}`;
  switch (choices.drill) {
    case "scales":
      return [catalogue.roots[choices.root], catalogue.scales[choices.scale]]
        .filter(Boolean)
        .join(" ");
    case "positions":
      return named("Position", chosen(catalogue.positions, choices.positions));
    case "strings":
      return named("String", chosen(catalogue.strings, choices.strings));
    default:
      return [
        list.format(chosen(catalogue.qualities, choices.qualities)),
        named("position", chosen(catalogue.positions, choices.chordPositions)),
      ]
        .filter(Boolean)
        .join(", ");
  }
}

// What the closed options say.
function chosenOptions(choices) {
  const { drill, sharps, flats, topThree, hint } = choices;
  const above = drill === "strings" ? chosenIntervals(choices) : [];
  const parts = [];
  if (drill === "positions" || drill === "strings") {
    const signs = [sharps && "sharps", flats && "flats"].filter(Boolean);
    parts.push(signs.length > 0 ? signs.join(" and ") : "no sharps or flats");
  }
  if (above.length > 0) {
    parts.push(`${list.format(above)} above`);
  }
  if (drill === "chords" && topThree) {
    parts.push("top 3 strings");
  }
  parts.push(hint ? "places shown after 5 s" : "places not shown");
  return parts.join(", ");
}

function choose(change) {
  const choices = practice.choices();
  change(choices);
  practice.choose(choices);
  save();
  showChoices();
}

function stepDrill(steps) {
  const names = Object.keys(DRILLS);
  choose((choices) => {
    const next = names.indexOf(choices.drill) + steps;
    choices.drill = names[(next + names.length) % names.length];
  });
}

// Listening

async function openInput(deviceId) {
  microphone = await openMicrophone({
    deviceId,
    sampleRate: flashcard.SAMPLE_RATE,
    onSamples: hear,
    onLost: () => stop("The input was disconnected."),
  });
  practice.changeInput();
  localStorage.setItem(INPUT_KEY, microphone.name);
  const inputs = await listInputs();
  element("input").replaceChildren(
    ...inputs.map((input, i) => new Option(input.label || `Input ${i + 1}`, input.deviceId)),
  );
  element("input").value = microphone.deviceId;
}

async function closeInput() {
  const closing = microphone;
  microphone = null;
  await closing?.close();
}

// Opens the input that was used last, unless one is open. Returns whether that worked.
async function listen() {
  if (isOpening) {
    return false;
  }
  if (microphone) {
    return true;
  }
  isOpening = true;
  element("go").disabled = true;
  showMessage("Waiting for the microphone…");
  try {
    const name = localStorage.getItem(INPUT_KEY);
    const inputs = await listInputs().catch(() => []);
    await openInput(inputs.find((input) => name && input.label === name)?.deviceId);
    lastSound = performance.now();
    return true;
  } catch (error) {
    showChoices();
    showMessage(error.message, true);
    return false;
  } finally {
    isOpening = false;
  }
}

function hear(samples) {
  const now = performance.now();
  if (main.dataset.screen === "practice") {
    if (practice.hear(samples, now)) {
      save();
    }
  } else if (main.dataset.screen === "tuner") {
    tuning = practice.tune(samples, now);
  } else {
    return;
  }
  const level = practice.level();
  showLevel(level);
  if (level > SILENCE) {
    lastSound = now;
  }
}

function showLevel(level) {
  const percent = Math.max(0, Math.min(100, 100 * (1 - level / QUIETEST)));
  element("level").setAttribute("aria-valuenow", Math.round(percent));
  element("level").style.setProperty("--level", `${percent}%`);
}

function inputProblem(now) {
  if (now - lastSound > 1000 * SILENCE_SECONDS) {
    return "Nothing to hear. Is this the right input?";
  }
  if (microphone && Object.values(microphone.processing).includes(true)) {
    return "This browser changes the sound, so notes may be missed.";
  }
  return "";
}

// Ends practising or tuning.
async function stop(problem = "") {
  staff.endSession();
  showSetup();
  if (problem) {
    showMessage(problem, true);
  }
  element("go").focus({ preventScroll: true });
  await closeInput();
}

// Practice

async function start() {
  if (!(await listen())) {
    return;
  }
  // The choices may have changed while the microphone was opened.
  if (!practice.start(performance.now())) {
    await stop();
    return;
  }
  showScreen("practice", "Finish");
  revealed = "";
  shownNumber = 0;
  neck.showPlaces([]);
  const choices = practice.choices();
  const parts = { positions: choices.positions, strings: choices.strings }[choices.drill];
  staff.startSession(practice.preview().staff, parts?.filter(Boolean).length > 1);
  drawSession();
  element("title").focus();
}

function drawSession() {
  if (main.dataset.screen !== "practice") {
    return;
  }
  const now = performance.now();
  const state = practice.state(now);
  staff.showSession(state);

  const [{ title, detail, part }] = state.queue;
  if (state.number !== shownNumber) {
    shownNumber = state.number;
    element("title").textContent = title;
    neck.highlight(part);
  }
  setText("detail", detail);
  showAdvice(`${INSTRUCTIONS[state.unit]} ${state.answers} answered.`);
  const places = JSON.stringify(state.places);
  if (places !== revealed) {
    revealed = places;
    neck.showPlaces(state.places);
  }
  requestAnimationFrame(drawSession);
}

// Tuner

async function openTuner() {
  if (!(await listen())) {
    return;
  }
  showScreen("tuner", "Done");
  element("tuned").disabled = practice.preview().count === 0;
  neck.showPlaces([]);
  neck.highlight(null);
  tuning = null;
  tunedString = null;
  drawTuner();
  element("title").focus();
}

function drawTuner() {
  if (main.dataset.screen !== "tuner") {
    return;
  }
  tuningScale.show(tuning);
  main.toggleAttribute("data-in-tune", tuning?.inTune ?? false);
  setText("title", tuning ? stringNames[tuning.string] : "Tuner");
  showAdvice(tuning ? tuningAdvice(tuning) : TUNER_TEXT);
  const string = tuning?.string ?? null;
  if (string !== tunedString) {
    tunedString = string;
    neck.highlight(tuning && { frets: null, strings: [string] });
  }
  requestAnimationFrame(drawTuner);
}

function tuningAdvice({ cents, inTune }) {
  if (inTune) {
    return "In tune.";
  }
  const [error, advice] = cents > 0 ? ["sharp", "loosen"] : ["flat", "tighten"];
  return `${Math.abs(cents).toFixed(0)} cents ${error}: ${advice} the string.`;
}

// Controls

function showTheme() {
  const night = practice.theme() === "night";
  document.documentElement.dataset.theme = practice.theme();
  element("theme").textContent = night ? "Light theme" : "Dark theme";
}

function toggleTheme() {
  practice.setTheme(practice.theme() === "night" ? "paper" : "night");
  save();
  showTheme();
}

function goBack() {
  if (main.dataset.screen !== "setup") {
    stop();
  }
}

// Fills an element with buttons: { label, name }, where the name is for those who
// cannot see what the label belongs to.
function addButtons(id, entries, onClick) {
  element(id).append(
    ...entries.map(({ label, name }, i) => {
      const button = document.createElement("button");
      button.type = "button";
      button.textContent = label;
      if (name) {
        button.setAttribute("aria-label", name);
        button.title = name;
      }
      button.onclick = () => choose((choices) => onClick(choices, i));
      return button;
    }),
  );
}

const labelled = (labels) => labels.map((label) => ({ label }));
const positions = catalogue.positions.map((label, i) => ({
  label,
  name: `Position ${label}, frets ${i + 1} to ${i + 4}`,
}));
addButtons("drills", labelled(Object.values(DRILLS).map(({ name }) => name)), (choices, i) => {
  choices.drill = Object.keys(DRILLS)[i];
});
addButtons("root", labelled(catalogue.roots), (choices, i) => (choices.root = i));
addButtons("scale", labelled(catalogue.scales), (choices, i) => (choices.scale = i));
const lists = {
  positions,
  chordPositions: positions,
  strings: catalogue.strings.map((label, i) => ({
    label,
    name: stringNames[i],
  })),
  intervals: catalogue.intervals,
  qualities: labelled(catalogue.qualities),
};
for (const name of LISTS) {
  addButtons(name, lists[name], (choices, i) => (choices[name][i] = !choices[name][i]));
}
for (const name of CHECKBOXES) {
  element(name).onchange = ({ target }) => choose((choices) => (choices[name] = target.checked));
}
element("advanced").onclick = () => choose((choices) => (choices.advanced = !choices.advanced));
element("go").onclick = start;
element("tuned").onclick = start;
element("back").onclick = goBack;
element("tuner").onclick = openTuner;
element("theme").onclick = toggleTheme;
element("input").onchange = async ({ target }) => {
  const deviceId = target.value;
  isOpening = true;
  await closeInput();
  try {
    await openInput(deviceId);
  } catch (error) {
    await stop(error.message);
  } finally {
    isOpening = false;
  }
  if (main.dataset.screen === "setup") {
    await closeInput(); // the player went back in the meantime
  }
};

document.addEventListener("keydown", (event) => {
  const isOn = (control) => event.target.closest(control) !== null;
  if (isOn("select") || event.repeat || event.ctrlKey || event.altKey || event.metaKey) {
    return;
  }
  if (event.key === "Enter") {
    if (isOn("button, summary")) {
      return; // which it clicks
    }
    if (main.dataset.screen === "setup") {
      element("go").click();
    } else if (main.dataset.screen === "practice" && practice.cheat(performance.now())) {
      save();
    }
  } else if (event.key === "Backspace") {
    goBack();
  } else if (event.key === "l") {
    toggleTheme();
  } else if (event.key === "t" && main.dataset.screen === "tuner") {
    goBack();
  } else if (event.key === "t" && main.dataset.screen === "setup") {
    openTuner();
  } else if (main.dataset.screen === "setup") {
    const drill = Object.keys(DRILLS)[Number(event.key) - 1];
    if (drill) {
      choose((choices) => (choices.drill = drill));
    } else if (event.key === "ArrowLeft" || event.key === "ArrowRight") {
      stepDrill(event.key === "ArrowLeft" ? -1 : 1);
    }
  }
});

showLevel(QUIETEST);
showTheme();
main.hidden = false;
showSetup();
