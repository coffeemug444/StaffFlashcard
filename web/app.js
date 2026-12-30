import createFlashcard from "./flashcard.js";
import { listInputs, openMicrophone } from "./microphone.js";
import { Neck, heatColor } from "./neck.js";
import { Staff } from "./staff.js";

const STORAGE_KEY = "staff_flashcard";
const INPUT_KEY = "staff_flashcard_input"; // the name of the input used last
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
    text: "Pick one or more positions. You will be asked for the notes within these frets.",
    missing: "Pick a position to start.",
  },
  strings: {
    name: "Strings",
    text: "Pick one or more strings. You will be asked for the notes along them.",
    missing: "Pick a string to start.",
  },
  chords: {
    name: "Chords",
    text: "Pick positions and chord types. You will be asked for these chords on every root.",
    missing: "Pick a position and a chord type to start.",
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

let microphone = null;
let lastSound = 0; // when something was heard that is loud enough
let revealed = ""; // the places the neck shows, as text
let shownNumber = 0; // of the target that the words and the neck are about

function save() {
  try {
    localStorage.setItem(STORAGE_KEY, practice.saved());
  } catch {
    // Storage is full or not allowed: practising works without it.
  }
}

function showMessage(text, isError = false) {
  if (element("message").textContent !== text) {
    element("message").textContent = text;
  }
  element("message").classList.toggle("error", isError);
}

function showScreen(name, { title, text, back = "", go = "" }) {
  main.dataset.screen = name;
  element("title").textContent = title;
  element("text").textContent = text;
  element("back").textContent = back;
  element("go").textContent = go;
  element("go").disabled = false;
  showMessage("");
}

const plural = (count, word) => `${count} ${word}${count === 1 ? "" : "s"}`;

// Setup

function showSetup() {
  showScreen("setup", { title: "", text: "", go: "Start practice" });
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
  const { text, missing } = DRILLS[choices.drill];
  element("text").textContent = text;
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
  main.toggleAttribute("data-advanced", advanced);

  const { count, unit, staff: positions, key, part, places } = practice.preview();
  staff.showRange(positions, key);
  neck.highlight(part);
  neck.showPlaces(places);
  element("go").disabled = count === 0;
  // The highest string has none above it for a second note.
  const needsRoot = choices.drill === "strings" && choices.intervals.includes(true);
  showMessage(
    count > 0 ? plural(count, unit) : needsRoot ? "Pick a string for the lower note." : missing,
  );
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

// Practice

async function openInput(deviceId) {
  microphone = await openMicrophone({
    deviceId,
    sampleRate: flashcard.SAMPLE_RATE,
    onSamples: hear,
    onLost: () => finish("The input was disconnected."),
  });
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

async function start() {
  element("go").disabled = true;
  showMessage("Waiting for the microphone…");
  try {
    const name = localStorage.getItem(INPUT_KEY);
    const inputs = await listInputs().catch(() => []);
    await openInput(inputs.find((input) => name && input.label === name)?.deviceId);
  } catch (error) {
    element("go").disabled = false;
    showMessage(error.message, true);
    return;
  }
  practice.start(performance.now());
  showScreen("practice", { title: "", text: "", back: "Finish" });
  element("hearing").hidden = false;
  lastSound = performance.now();
  revealed = "";
  shownNumber = 0;
  neck.showPlaces([]);
  staff.endSession();
  drawSession();
  element("title").focus();
}

function hear(samples) {
  if (main.dataset.screen !== "practice") {
    return;
  }
  const now = performance.now();
  const power = samples.reduce((sum, sample) => sum + sample * sample, 0) / samples.length;
  const level = Math.max(-60, 10 * Math.log10(power / 32768 ** 2));
  element("level").value = level;
  if (level > SILENCE) {
    lastSound = now;
  }
  if (practice.hear(samples, now)) {
    save();
  }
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
  const place = detail ? `${detail}. ` : "";
  const text = `${place}${INSTRUCTIONS[state.unit]} ${state.answers} answered.`;
  if (element("text").textContent !== text) {
    element("text").textContent = text;
  }
  const places = JSON.stringify(state.places);
  if (places !== revealed) {
    revealed = places;
    neck.showPlaces(state.places);
  }
  showMessage(sessionMessage(now));
  requestAnimationFrame(drawSession);
}

function sessionMessage(now) {
  if (now - lastSound > 1000 * SILENCE_SECONDS) {
    return "Nothing to hear. Is this the right input?";
  }
  if (microphone && Object.values(microphone.processing).includes(true)) {
    return "This browser changes the sound of the input, so some notes may be missed.";
  }
  return "";
}

async function finish(problem = "") {
  const today = new Date();
  const date = [today.getFullYear(), today.getMonth() + 1, today.getDate()]
    .map((number) => String(number).padStart(2, "0"))
    .join("-");
  const summary = practice.finish(date);
  save();
  staff.endSession();
  element("hearing").hidden = true;
  if (summary) {
    showSummary(summary);
  } else {
    showSetup(); // too short for a summary
  }
  if (problem) {
    showMessage(problem, true);
  }
  element("title").focus();
  await closeInput();
}

// Summary

function showSummary({ answers, seconds, mistakes, unit, slowest, places }) {
  const missed = mistakes > 0 ? `, ${mistakes} missed` : "";
  // The neck shows how quickly notes were found, or how to play the slowest chord.
  const isNotes = unit === "note";
  const slowestShown = isNotes ? "" : ` The neck shows ${slowest[0].label}.`;
  showScreen("summary", {
    title: "How it went",
    text: `${plural(answers, unit)} answered in ${seconds.toFixed(1)} seconds on average${missed}. These took you longest.${slowestShown}`,
    back: "Change setup",
    go: "Play again",
  });
  staff.showLabelled(
    slowest.slice(0, 6).map((item) => ({
      notes: item.notes,
      lines: [
        item.label,
        `${item.seconds.toFixed(1)} s${item.mistakes > 0 ? `, ${item.mistakes} missed` : ""}`,
      ],
    })),
  );
  neck.highlight(null);
  neck.showPlaces(isNotes ? places : slowest[0].places);
  element("legend").hidden = !isNotes;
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
  if (main.dataset.screen === "practice") {
    finish();
  } else if (main.dataset.screen === "summary") {
    showSetup();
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
    name: i === 0 ? "Low E string" : i === 5 ? "High e string" : `${label} string`,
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
for (let i = 0; i < 5; ++i) {
  const dot = document.createElement("span");
  dot.style.background = heatColor(1 + i);
  element("heat").append(dot);
}
element("go").onclick = start;
element("back").onclick = goBack;
element("theme").onclick = toggleTheme;
element("input").onchange = async ({ target }) => {
  const deviceId = target.value;
  await closeInput();
  try {
    await openInput(deviceId);
  } catch (error) {
    finish(error.message);
  }
};

document.addEventListener("keydown", (event) => {
  const isOn = (control) => event.target.closest(control) !== null;
  if (isOn("select") || event.repeat || event.ctrlKey || event.altKey || event.metaKey) {
    return;
  }
  if (event.key === "Enter") {
    if (isOn("button")) {
      return; // which it clicks
    }
    if (main.dataset.screen !== "practice") {
      element("go").click();
    } else if (practice.cheat(performance.now())) {
      save();
    }
  } else if (event.key === "Backspace") {
    goBack();
  } else if (event.key === "l") {
    toggleTheme();
  } else if (main.dataset.screen === "setup") {
    const drill = Object.keys(DRILLS)[Number(event.key) - 1];
    if (drill) {
      choose((choices) => (choices.drill = drill));
    } else if (event.key === "ArrowLeft" || event.key === "ArrowRight") {
      stepDrill(event.key === "ArrowLeft" ? -1 : 1);
    }
  }
});

showTheme();
showSetup();
