// A WAV file of 16-bit mono samples, given as a list of Int16Arrays.
export function wavFile(blocks, sampleRate) {
  const dataBytes = 2 * blocks.reduce((count, block) => count + block.length, 0);
  const header = new DataView(new ArrayBuffer(44));
  const text = (offset, letters) =>
    [...letters].forEach((letter, i) => header.setUint8(offset + i, letter.charCodeAt(0)));

  text(0, "RIFF");
  header.setUint32(4, 36 + dataBytes, true);
  text(8, "WAVE");
  text(12, "fmt ");
  header.setUint32(16, 16, true); // size of this part
  header.setUint16(20, 1, true); // PCM
  header.setUint16(22, 1, true); // channels
  header.setUint32(24, sampleRate, true);
  header.setUint32(28, sampleRate * 2, true); // bytes per second
  header.setUint16(32, 2, true); // bytes per sample
  header.setUint16(34, 16, true); // bits per sample
  text(36, "data");
  header.setUint32(40, dataBytes, true);
  return new Blob([header, ...blocks], { type: "audio/wav" });
}
