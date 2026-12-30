// Runs on the browser's audio thread: gathers what the microphone hears into
// blocks and passes them on to the page.

const BLOCK_SAMPLES = 1024; // about 23 ms

class Capture extends AudioWorkletProcessor {
  #block = new Float32Array(BLOCK_SAMPLES);
  #filled = 0;

  process(inputs) {
    const samples = inputs[0][0]; // missing while nothing is connected
    if (samples) {
      for (const sample of samples) {
        this.#block[this.#filled++] = sample;
        if (this.#filled === BLOCK_SAMPLES) {
          this.port.postMessage(this.#block, [this.#block.buffer]);
          this.#block = new Float32Array(BLOCK_SAMPLES);
          this.#filled = 0;
        }
      }
    }
    return true;
  }
}

registerProcessor("capture", Capture);
