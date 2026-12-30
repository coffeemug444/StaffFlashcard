// What browsers do to a microphone's sound for calls. It ruins music: noise
// suppression takes ringing notes for noise, and automatic gain hides which
// notes were struck. A browser may ignore being asked to leave it out, so look
// at `processing` of the opened microphone.
const PROCESSING = ["echoCancellation", "noiseSuppression", "autoGainControl", "voiceIsolation"];

// Why an input cannot be opened, by the name of the browser's error.
const REASONS = {
  NotAllowedError: "This page may not use the microphone. Allow it next to the address, then try again.",
  NotFoundError: "No microphone was found. Connect one, then try again.",
  NotReadableError: "The microphone could not be opened. Another program may be using it.",
};

// The inputs to choose from. Browsers only name them once the page was allowed
// to listen.
export async function listInputs() {
  if (!navigator.mediaDevices) {
    return [];
  }
  const devices = await navigator.mediaDevices.enumerateDevices();
  return devices.filter((device) => device.kind === "audioinput" && device.deviceId);
}

// Listens to an input, or to the default one without a `deviceId`. Calls
// `onSamples` with blocks of 16-bit mono samples at `sampleRate`, and `onLost`
// if the input goes away.
export async function openMicrophone({ deviceId, sampleRate, onSamples, onLost }) {
  if (!navigator.mediaDevices) {
    throw new Error("Browsers only let a page listen over https, or on localhost.");
  }
  const audio = { channelCount: 1 };
  for (const name of PROCESSING) {
    audio[name] = false;
  }
  if (deviceId) {
    audio.deviceId = { exact: deviceId };
  }
  const stream = await navigator.mediaDevices.getUserMedia({ audio }).catch((error) => {
    throw new Error(REASONS[error.name] ?? `The microphone could not be opened: ${error.message}`);
  });
  const [track] = stream.getAudioTracks();

  let context;
  const close = async () => {
    track.onended = null;
    track.stop();
    await context?.close();
  };
  try {
    // The browser converts from whatever rate the input has.
    context = new AudioContext({ sampleRate });
    await context.audioWorklet.addModule(new URL("captureWorklet.js", import.meta.url));
    const capture = new AudioWorkletNode(context, "capture", {
      channelCount: 1,
      channelCountMode: "explicit",
    });
    capture.port.onmessage = ({ data }) => onSamples(toInt16(data));
    context.createMediaStreamSource(stream).connect(capture);
    // It plays nothing, but some browsers only run what leads to the speakers.
    capture.connect(context.destination);
    await context.resume();
  } catch (error) {
    await close();
    throw error;
  }
  track.onended = onLost;

  const settings = track.getSettings();
  return {
    name: track.label,
    deviceId: settings.deviceId,
    // For each kind: true, false, or undefined if the browser does not say.
    processing: Object.fromEntries(PROCESSING.map((name) => [name, settings[name]])),
    close,
  };
}

function toInt16(samples) {
  return Int16Array.from(samples, (sample) =>
    Math.max(-32768, Math.min(32767, Math.round(sample * 32768))),
  );
}
