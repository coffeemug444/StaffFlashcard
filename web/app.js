import createFlashcard from "./flashcard.js";
import { listInputs, openMicrophone } from "./microphone.js";
import { Neck, heatColor } from "./neck.js";
import { Staff } from "./staff.js";

const STORAGE_KEY = "staff_flashcard";
const INPUT_KEY = "staff_flashcard_input"; // the name of the input used last
const SILENCE = -55; // dB; a guitar that is played is louder
const SILENCE_SECONDS = 8;

const element = (id) => document.getElementById(id);
const main = document.querySelector("main");

const flashcard = await createFlashcard();
const saved = localStorage.getItem(STORAGE_KEY);
const practice = new flashcard.Practice(saved ?? "");
if (saved === null && matchMedia("(prefers-color-scheme: light)").matches) {
  practice.setTheme("paper");
}

const fretboard = flashcard.fretboard();
await document.fonts.load('1em "Music"', "\u{1D11E}"); // or the first notes are boxes
const neck = new Neck(element("neck"), fretboard);
const staff = new Staff(element("staff"));

let microphone = null;
let lastSound = 0; // when something was heard that is loud enough
let revealed = ""; // the places the neck shows, as text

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
  showScreen("setup", {
    title: "Where on the neck?",
    text: "Pick one or more positions. The staff shows the notes they cover.",
    go: "Start practice",
  });
  neck.showPlaces([]);
  showChoices();
}

function showChoices() {
  const choices = practice.choices();
  [...element("positions").children].forEach((button, i) => {
    button.setAttribute("aria-pressed", choices.positions[i]);
  });
  for (const name of ["sharps", "flats", "hint"]) {
    element(name).checked = choices[name];
  }
  const chosen = fretboard.positions.filter((_, i) => choices.positions[i]);
  neck.highlight(chosen.flatMap((position) => position.frets));

  const { count, staff: positions } = practice.range();
  staff.showRange(positions);
  element("go").disabled = count === 0;
  showMessage(count === 0 ? "Pick a position to start." : plural(count, "note"));
}

function choose(change) {
  const choices = practice.choices();
  change(choices);
  practice.choose(choices);
  save();
  showChoices();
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

  const position = fretboard.positions.find(({ name }) => name === state.queue[0].title);
  const title = `Position ${position.name}`;
  if (element("title").textContent !== title) {
    element("title").textContent = title;
    neck.highlight(position.frets);
  }
  const text = `Play the note on the staff. ${state.answers} answered.`;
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

function showSummary({ answers, seconds, mistakes, slowest, places }) {
  const missed = mistakes > 0 ? `, ${mistakes} missed` : "";
  showScreen("summary", {
    title: "How it went",
    text: `${plural(answers, "note")} answered in ${seconds.toFixed(1)} seconds on average${missed}. These took you longest:`,
    back: "Change setup",
    go: "Play again",
  });
  staff.showLabelled(
    slowest.slice(0, 6).map((item) => ({
      note: item.note,
      lines: [
        item.label,
        `${item.seconds.toFixed(1)} s${item.mistakes > 0 ? `, ${item.mistakes} missed` : ""}`,
      ],
    })),
  );
  neck.highlight([]);
  neck.showPlaces(places);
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

fretboard.positions.forEach(({ name, frets }, i) => {
  const button = document.createElement("button");
  button.type = "button";
  button.textContent = name;
  const fretted = frets.filter((fret) => fret > 0);
  button.setAttribute("aria-label", `Position ${name}, frets ${fretted[0]} to ${fretted.at(-1)}`);
  button.onclick = () => choose(({ positions }) => (positions[i] = !positions[i]));
  element("positions").append(button);
});
for (const name of ["sharps", "flats", "hint"]) {
  element(name).onchange = ({ target }) => choose((choices) => (choices[name] = target.checked));
}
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
  const onControl = event.target.closest("button, select") !== null;
  if (onControl || event.repeat || event.ctrlKey || event.altKey || event.metaKey) {
    return;
  }
  if (event.key === "Enter") {
    if (main.dataset.screen !== "practice") {
      element("go").click();
    } else if (practice.cheat(performance.now())) {
      save();
    }
  } else if (event.key === "Backspace") {
    goBack();
  } else if (event.key === "l") {
    toggleTheme();
  }
});

showTheme();
showSetup();
