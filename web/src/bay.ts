const berths = [
  [.095, 47], [.78, 62], [.93, 30], [.237, 23], [.15, 72], [.86, 45],
  [.72, 31], [.31, 56], [.05, 15], [.89, 70], [.19, 36], [.8, 16],
];
// Keep the landing visible on either side of the shell on a phone.
const narrowX = [.063, .896, .941, .125, .092, .895, .84, .135, .052, .94, .095, .88];

// Extend the native 240×220 coast around the hanging badge. Keep the sun and
// lighthouse at opposite edges, without stretching individual pixels.
export class Bay {
  private context: CanvasRenderingContext2D;
  private plate!: ImageData;
  private sky = 0;
  private output!: Uint32Array;
  private samples!: Uint16Array;
  private mappedPhase = -1;

  constructor(private canvas: HTMLCanvasElement) {
    this.context = canvas.getContext('2d', { alpha: false })!;
    this.resize();
  }

  resize() {
    const aspect = this.canvas.clientWidth / this.canvas.clientHeight;
    const height = Math.round(Math.min(400, Math.max(252, 160 / aspect)));
    const width = Math.max(1, Math.round(height * aspect));
    if (this.plate && this.canvas.width === width && this.canvas.height === height) return;
    this.canvas.width = width;
    this.canvas.height = height;
    this.sky = Math.round(height * .5) - 96;
    this.plate = this.context.createImageData(this.canvas.width, 220);
    this.output = new Uint32Array(this.plate.data.buffer);
    this.samples = new Uint16Array(this.output.length);
    this.mappedPhase = -1;
  }

  private mapCoast(phase: number) {
    const width = this.canvas.width;
    const sun = [161, 163, 163, 156][phase];
    const narrow = width < 256;
    const sunX = Math.round(width * (narrow ? .11 : .21));
    const towerX = Math.round(width * (narrow ? .91 : .845));
    // Reflect the sunlit side of the bay around its light source. Preserve
    // the planet and its rings, then set the beacon on the eastern ridge.
    for (let x = 0; x < width; x++) {
      const dx = x - sunX, tx = x - towerX;
      const distance = Math.abs(dx);
      const base = distance < sun ? sun - distance : 105 - Math.abs((distance - sun) % 210 - 105);
      for (let y = 0; y < 220; y++) {
        let sample = base;
        if (phase === 3 && distance < 33 && y >= 32 && y <= 75) sample = sun + dx;
        if (y >= 47 && y < 96) {
          // Silhouette of the tower and headland in scripts/bake.cpp.
          const edge = y < 50 ? 0 : y < 55 ? y - 49 : y < 61 ? 4 : y < 63 ? 6 :
                       y < 82 ? 3 + Math.floor((y - 62) / 9) : 7 + (y - 82) * 2;
          if (Math.abs(tx) <= edge) sample = 211 + Math.max(-19, Math.min(28, tx));
        }
        this.samples[y * width + x] = y * 240 + sample;
      }
    }
    this.mappedPhase = phase;
  }

  draw(source: Uint8ClampedArray, time: number, phase: number, boats: number, splashMs: number) {
    const c = this.context, { width, height } = this.canvas;
    const { samples, output } = this;
    if (this.mappedPhase !== phase) this.mapCoast(phase);
    const input = new Uint32Array(source.buffer, source.byteOffset, source.byteLength / 4);
    for (let i = 0; i < output.length; i++) output[i] = input[samples[i]];
    const data = this.plate.data;
    const sky = c.createLinearGradient(0, 0, 0, this.sky);
    sky.addColorStop(0, ['#102444', '#07294a', '#160f36', '#070b1e'][phase]);
    sky.addColorStop(1, `rgb(${data[0]},${data[1]},${data[2]})`);
    c.fillStyle = '#09141e';
    c.fillRect(0, 0, width, height);
    c.fillStyle = sky;
    c.fillRect(0, 0, width, this.sky);
    c.putImageData(this.plate, 0, this.sky);
    const box = (x: number, y: number, w: number, h: number, color: string) => {
      c.fillStyle = color;
      c.fillRect(Math.round(x), Math.round(y), w, h);
    };
    if (phase !== 1) {
      for (let i = 0; i < width / (phase === 3 ? 2 : 6); i++) {
        const x = (i * 211.31 + 97) % width, y = (i * i * 17.24 + 13) % (this.sky + 35);
        const glow = Math.sin(time / 680 + i * 2);
        box(x, y, 1, 1, glow > .2 ? '#fff1c9' : '#eca5c980');
        if (i % 7 === 0 && glow > .7) {
          box(x - 1, y, 3, 1, '#ffd585');
          box(x, y - 1, 1, 3, '#ffe8ae');
        }
      }
    }
    for (let i = 0; i < Math.min(boats, berths.length); i++) {
      const [position, depth] = berths[i];
      const x = Math.round(width * (width < 256 ? narrowX[i] : position) + 4 * Math.sin(time / 2400 + i));
      const y = Math.round(this.sky + 96 + depth + Math.sin(time / 750 + i));
      const size = y > this.sky + 135 ? 7 : 5;
      if (i === (boats - 1) % berths.length && splashMs >= 0 && splashMs < 900) {
        // A pair of pixel-wide wave fronts around the newest boat.
        for (const age of [splashMs, splashMs - 170]) {
          if (age < 0) continue;
          const spread = Math.sqrt(age / 900);
          const radius = Math.round(5 + spread * 18);
          c.globalAlpha = 1 - splashMs / 900;
          for (let dx = -radius; dx <= radius; dx++) {
            const dy = Math.round(Math.sqrt(radius * radius - dx * dx) * .29);
            box(x + dx, y + 2 - dy, 1, 1, '#7beace');
            box(x + dx, y + 2 + dy, 1, 1, '#fff9d9');
          }
        }
        c.globalAlpha = 1;
      }
      if (phase >= 2) {
        const light = c.createRadialGradient(x, y, 0, x, y, size * 2);
        light.addColorStop(0, '#ff8c52a0');
        light.addColorStop(1, '#ff8c5200');
        c.fillStyle = light;
        c.fillRect(x - 16, y - 16, 32, 32);
      }
      for (let j = 0; j < size - 2; j++) {
        box(x - j, y - size + j, j + 1, 1, '#fff7c8');
        box(x + 1, y - size + j, j, 1, '#ffad60');
      }
      box(x - size, y - 2, size * 2, 1, '#fff9d9');
      box(x - size + 1, y - 1, size * 2 - 2, 1, '#ffe1ab');
      box(x - size + 2, y, size * 2 - 4, 1, '#b08175');
      box(x - 3, y + 3, 6, 1, phase >= 2 ? '#ffb855' : '#a9d8dc');
      box(x - 1, y + 5, 3, 1, phase >= 2 ? '#bf5843' : '#96b6d6');
    }
  }
}
