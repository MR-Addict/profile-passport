// Extend the native 240×220 coast around the hanging badge. Keep the sun and
// lighthouse at opposite edges, without stretching individual pixels.
export class Bay {
  private context: CanvasRenderingContext2D;
  private plate!: ImageData;
  private sky = 0;
  private sunX = 0;
  private output!: Uint32Array;
  private samples!: Uint16Array;
  private mappedPhase = -1;

  constructor(private canvas: HTMLCanvasElement, private device: HTMLElement) {
    this.context = canvas.getContext('2d', { alpha: false })!;
    this.resize();
  }

  resize() {
    const aspect = this.canvas.clientWidth / this.canvas.clientHeight;
    const height = Math.round(Math.min(400, Math.max(252, 160 / aspect)));
    const width = Math.max(1, Math.round(height * aspect));
    // Keep the sun clear of the actual shell in both one- and two-column layouts.
    const sunX = Math.round(width * Math.min(.16, .54 * this.device.offsetLeft / this.canvas.clientWidth));
    if (this.plate && this.canvas.width === width && this.canvas.height === height && this.sunX === sunX) return;
    this.sunX = sunX;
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
    const sunX = this.sunX;
    const towerX = Math.round(width * (narrow ? .91 : .885));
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

  draw(source: Uint8ClampedArray, time: number, phase: number) {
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
  }
}
