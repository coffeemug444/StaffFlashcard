import createFlashcard from "./flashcard.js";
import { listInputs, openMicrophone } from "./microphone.js";
import { wavFile } from "./wav.js";

const PROCESSING_NAMES = {
  echoCancellation: "Echo cancellation",
  noiseSuppression: "Noise suppression",
  autoGainControl: "Automatic gain",
  voiceIsolation: "Voice isolation",
};
const LOUDEST = 32767;

const element = (id) => document.getElementById(id);
const flashcard = await createFlashcard();
const listener = new flashcard.Listener();

let microphone = null;
let recording = []; // everything heard since the start, as the detector got it
let loudest = 0; // of these samples

function showMessage(text) {
  element("message").textContent = text;
  element("message").hidden = !text;
}

function showLevel(samples) {
  let sum = 0;
  let peak = 0;
  for (const sample of samples) {
    sum += sample * sample;
    peak = Math.max(peak, Math.abs(sample));
  }
  const level = 10 * Math.log10(sum / samples.length / LOUDEST ** 2);
  element("level").value = Math.max(-60, level);
  if (peak > loudest) {
    loudest = peak;
    element("loudest").textContent = `${(20 * Math.log10(peak / LOUDEST)).toFixed(0)} dB`;
  }
  if (peak >= LOUDEST) {
    element("clipped").hidden = false; // until the next start
  }
}

function showStruck(seconds, notes) {
  const time = document.createElement("time");
  time.textContent = `${seconds.toFixed(2)} s`;
  const line = document.createElement("li");
  line.append(time, notes.join(" "));
  element("struck").prepend(line);
}

function showProcessing(processing) {
  const lines = Object.entries(PROCESSING_NAMES).flatMap(([key, name]) => {
    const term = document.createElement("dt");
    term.textContent = name;
    const state = document.createElement("dd");
    const on = processing[key];
    state.textContent = on === undefined ? "the browser does not say" : on ? "on" : "off";
    state.className = on === undefined ? "" : on ? "on" : "off";
    return [term, state];
  });
  element("processing").replaceChildren(...lines);
}

async function showInputs(chosen) {
  const options = (await listInputs()).map(
    (input, i) => new Option(input.label || `Input ${i + 1}`, input.deviceId),
  );
  if (options.length > 0) {
    element("input").replaceChildren(...options);
    element("input").value = chosen;
  }
}

function toInt16(samples) {
  return Int16Array.from(samples, (sample) =>
    Math.max(-32768, Math.min(32767, Math.round(sample * 32768))),
  );
}

// Unlike the drills, this shows the input as it is, however quiet.
function hear(heard) {
  const samples = toInt16(heard);
  recording.push(samples);
  showLevel(samples);
  for (const { seconds, sounding, struck } of listener.hear(samples)) {
    element("sounding").textContent = sounding.join(" ") || "–";
    if (struck.length > 0) {
      showStruck(seconds, struck);
    }
  }
}

async function start() {
  recording = [];
  loudest = 0;
  element("loudest").textContent = "–";
  listener.reset();
  element("struck").replaceChildren();
  element("clipped").hidden = true;
  microphone = await openMicrophone({
    deviceId: element("input").value,
    sampleRate: flashcard.SAMPLE_RATE,
    onSamples: hear,
    onLost: () => change(stop, "The input was disconnected."),
  });
  showProcessing(microphone.processing);
  await showInputs(microphone.deviceId);
}

async function stop() {
  const closing = microphone;
  microphone = null;
  await closing?.close();
  element("sounding").textContent = "–";
  element("level").value = -60;
}

// Starting and stopping take a moment, in which the controls do nothing.
async function change(action, message = "") {
  const controls = [element("listen"), element("input"), element("save")];
  controls.forEach((control) => (control.disabled = true));
  showMessage(message);
  try {
    await action();
  } catch (error) {
    showMessage(error.message);
  }
  controls.forEach((control) => (control.disabled = false));
  element("listen").textContent = microphone ? "Stop" : "Start listening";
  element("save").disabled = microphone !== null || recording.length === 0;
}

element("listen").onclick = () => change(microphone ? stop : start);

element("input").onchange = () => {
  if (microphone) {
    change(async () => {
      await stop();
      await start();
    });
  }
};

element("save").onclick = () => {
  const link = document.createElement("a");
  link.href = URL.createObjectURL(wavFile(recording, flashcard.SAMPLE_RATE));
  link.download = `microphone-${new Date().toISOString().slice(0, 19).replaceAll(":", "-")}.wav`;
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 60_000);
};

element("listen").disabled = false;
