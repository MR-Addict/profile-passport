// Render the fallback, film covers and social preview from the same build as the live badge.
import { readFileSync, writeFileSync } from 'node:fs';
import { PNG } from 'pngjs';

const { instance } = await WebAssembly.instantiate(readFileSync('generated/studio.wasm'));
const studio = instance.exports;
studio._initialize();
function shot(hour, action, tick = action === 2 ? 2360 : 2000) {
  studio.studio_init();
  studio.studio_sync(0, 1797206400 + hour * 3600 + 32 * 60, 0);
  if (action !== undefined) studio.studio_action(1300, action);
  studio.studio_tick(tick);
  return Buffer.from(new Uint8Array(studio.memory.buffer, studio.studio_frame(), 240 * 320 * 4));
}

function poster(name, width, height, shots, scale, y) {
  const image = new PNG({ width, height });
  for (let i = 0; i < image.data.length; i += 4) image.data.writeUInt32BE(0x09141eff, i);
  shots.forEach((frame, index) => {
    const left = Math.round((index + .5) * width / shots.length - 120 * scale);
    for (let dy = 0; dy < 320 * scale; dy++) {
      for (let dx = 0; dx < 240 * scale; dx++) {
        const x = left + dx, row = y + dy;
        if (x < 0 || x >= width || row < 0 || row >= height) continue;
        const src = (Math.floor(dy / scale) * 240 + Math.floor(dx / scale)) * 4;
        image.data.writeUInt32BE(frame.readUInt32BE(src), (row * width + x) * 4);
      }
    }
  });
  writeFileSync('generated/public/' + name + '.png', PNG.sync.write(image));
}
const wave = shot(14, 0);
poster('badge', 240, 320, [wave], 1, 0);
poster('mechanics', 240, 142, [shot(22, 1, 3500)], 1, -50);
poster('first-light', 240, 142, [shot(17, 1)], 1, -40);
poster('reel', 240, 142, [shot(22, 2, 5530)], 1, -30);
poster('share', 1200, 630, [shot(6), wave, shot(17, 1), shot(22)], 1.25, 115);
