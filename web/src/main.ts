import { Bay } from './bay';
import wasm from '../generated/studio.wasm?init';
import short from '../../docs/media/First-Light.mp4?url';
import reel from '../../docs/media/CAEL.mp4?url';

interface Studio extends WebAssembly.Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  studio_init(): void;
  studio_sync(now: number, epoch: number, offsetMinutes: number): void;
  studio_action(now: number, action: number): void;
  studio_active(): number;
  studio_tick(now: number): number;
  studio_frame(): number;
  studio_coast(now: number): number;
}

const root = document.documentElement;
const screen = document.querySelector<HTMLButtonElement>('.screen')!;
const phases = document.querySelectorAll<HTMLButtonElement>('button[data-phase]');
const actions = document.querySelectorAll<HTMLButtonElement>('button[data-action]');
const dialog = document.querySelector('dialog')!;
const player = dialog.querySelector('video')!;
const reduced = matchMedia('(prefers-reduced-motion: reduce)');
const baySection = document.querySelector('#bay')!;

document.querySelectorAll<HTMLButtonElement>('[data-film]').forEach(button => {
  button.onclick = () => {
    player.src = [short, reel][Number(button.dataset.film)];
    player.setAttribute('aria-label', button.getAttribute('aria-label')!);
    dialog.showModal();
    player.play().catch(() => { /* Native play control remains available. */ });
  };
});
dialog.querySelector('button')!.onclick = () => dialog.close();
dialog.onclick = event => { if (event.target === dialog) dialog.close(); };
dialog.onclose = () => {
  player.pause();
  player.removeAttribute('src');
  player.load();
};

async function start() {
  const studio = (await wasm()).exports as Studio;
  studio._initialize();
  studio.studio_init();

  const ctx = document.querySelector<HTMLCanvasElement>('#badge')!.getContext('2d')!;
  const pixels = (ptr: number, height: number) => new Uint8ClampedArray(studio.memory.buffer, ptr, 240 * height * 4);
  const frame = new ImageData(pixels(studio.studio_frame(), 320), 240, 320);
  const bay = new Bay(document.querySelector<HTMLCanvasElement>('#sea')!);
  // In reduced motion mode render the already-open workshop on the first tick.
  const startTime = performance.now() - (reduced.matches ? 1200 : 0);
  let phase = 0, manual: number | null = null;
  let nextSync = 0, nextCoast = 0, active = -2, timer = 0;
  let visible = true;

  function sync(now: number) {
    const clock = new Date();
    const h = clock.getHours();
    phase = manual ?? (h < 5 || h >= 20 ? 3 : h < 8 ? 0 : h < 17 ? 1 : 2);
    if (manual !== null) clock.setHours([6, 14, 17, 22][phase]);
    studio.studio_sync(now, Math.floor(clock.getTime() / 1000), -clock.getTimezoneOffset());
    root.dataset.phase = String(phase);
    phases.forEach((button, i) => {
      button.setAttribute('aria-pressed', String(phase === i));
      button.title = manual === i ? '恢复当地时间' : button.getAttribute('aria-label')!;
    });
    nextSync = now + 10000 - clock.getTime() % 10000;
    nextCoast = 0;
  }

  function update(action?: number) {
    clearTimeout(timer);
    if (document.hidden || !visible || dialog.open) return;
    const now = Math.floor(performance.now() - startTime);
    if (now >= nextSync) sync(now);
    if (action !== undefined) studio.studio_action(now, action);
    if (studio.studio_tick(now)) ctx.putImageData(frame, 0, 0);

    const current = studio.studio_active();
    if (active !== current) {
      if (active === 1) {
        bay.addBoat();
        nextCoast = 0;
      }
      active = current;
      root.dataset.action = String(active);
      actions[2].setAttribute('aria-pressed', String(active === 2));
      actions[2].querySelector('span')!.textContent = active === 2 ? '退出穿越' : '无限工牌';
    }
    if (now >= nextCoast) {
      const time = reduced.matches ? 0 : now;
      bay.draw(pixels(studio.studio_coast(time), 220), time, phase);
      nextCoast = now + (reduced.matches ? 10000 : 160);
    }
    const delay = active >= 0 ? 50 : reduced.matches ? nextSync - now : 125;
    timer = window.setTimeout(update, delay);
  }

  sync(0);
  update();
  screen.onclick = () => update(0);
  screen.disabled = false;
  actions.forEach((button, i) => {
    button.disabled = false;
    button.onclick = () => update(i);
  });
  phases.forEach((button, i) => {
    button.disabled = false;
    button.onclick = () => {
      manual = manual === i ? null : i;
      nextSync = 0;
      update();
    };
  });
  const resume = () => { nextSync = 0; update(); };
  document.addEventListener('visibilitychange', resume);
  window.addEventListener('pageshow', resume);
  dialog.addEventListener('close', resume);
  reduced.addEventListener('change', resume);
  new ResizeObserver(() => { bay.resize(); resume(); }).observe(baySection);
  new IntersectionObserver(([entry]) => {
    visible = entry.isIntersecting;
    resume();
  }).observe(baySection);
  root.dataset.ready = 'true';
}
start().catch(error => {
  root.dataset.ready = 'fallback';
  screen.disabled = true;
  console.warn('工牌加载失败', error);
});
