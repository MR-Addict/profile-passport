import { Bay } from './bay';
import wasm from '../generated/studio.wasm?init';
import short from '../../docs/media/First-Light.mp4?url';
import reel from '../../docs/media/CAEL.mp4?url';
import mechanics from '../../docs/media/Mechanics.mp4?url';

interface Studio extends WebAssembly.Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  studio_init(): void;
  studio_sync(now: number, epoch: number, offsetMinutes: number): void;
  studio_action(now: number, action: number): void;
  studio_active(): number;
  studio_boats(): number;
  studio_ejection(): number;
  studio_portal_stage(): number;
  studio_tick(now: number): number;
  studio_frame(): number;
  studio_coast(now: number): number;
}

const root = document.documentElement;
const screen = document.querySelector<HTMLButtonElement>('.screen')!;
const phases = document.querySelectorAll<HTMLButtonElement>('button[data-phase]');
const actions = document.querySelectorAll<HTMLButtonElement>('button[data-action]');
const keys = document.querySelectorAll<HTMLButtonElement>('button[data-key]');
const portal = actions[2];
const portalKey = document.querySelector<HTMLButtonElement>('button[data-key="2"]')!;
const route = ['举起工牌', '珊瑚浅湾', '云顶空港', '星环电台', '返回工坊'];
const device = document.querySelector<HTMLElement>('.device')!;
const status = document.querySelector<HTMLElement>('#flight-status')!;
const dialog = document.querySelector('dialog')!;
const player = dialog.querySelector('video')!;
const reduced = matchMedia('(prefers-reduced-motion: reduce)');
const baySection = document.querySelector('#bay')!;

document.querySelectorAll<HTMLButtonElement>('[data-film]').forEach(button => {
  button.onclick = () => {
    player.src = [short, reel, mechanics][Number(button.dataset.film)];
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
  let startTime = performance.now() - (reduced.matches ? 1200 : 0);
  let phase = 0, manual: number | null = null;
  let nextSync = 0, nextCoast = 0, active = -2, timer = 0;
  let waypoint = -1;
  let visible = true, pausedAt: number | null = null;
  let boats = studio.studio_boats(), splashAt = -1000;
  root.dataset.boats = String(boats);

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
    const stamp = performance.now();
    if (document.hidden || !visible || dialog.open) {
      pausedAt ??= stamp;
      return;
    }
    // Freeze the current action offscreen. The workshop clock still follows local time.
    if (pausedAt !== null) {
      startTime += stamp - pausedAt;
      pausedAt = null;
    }
    const now = Math.floor(stamp - startTime);
    if (now >= nextSync) sync(now);
    if (action !== undefined) studio.studio_action(now, action);
    const dirty = studio.studio_tick(now);
    if (dirty) {
      const first = dirty >>> 16, end = dirty & 0xffff;
      ctx.putImageData(frame, 0, 0, 0, first, frame.width, end - first);
    }

    const current = studio.studio_active();
    if (active !== current) {
      active = current;
      root.dataset.action = String(active);
      if (active === 1) status.textContent = '纸飞机起飞，正在折成小船。';
      else if (active >= 0) status.textContent = '';
      portal.setAttribute('aria-pressed', String(active === 2));
      portalKey.setAttribute('aria-pressed', String(active === 2));
      portal.querySelector('span')!.textContent = active === 2 ? '退出穿越' : '无限工牌';
    }
    // The shared renderer owns the timeline, including skipped frames and exits.
    const stage = studio.studio_portal_stage();
    if (waypoint !== stage) {
      waypoint = stage;
      if (stage >= 0) {
        portal.style.setProperty('--journey', `${100 * (stage + 1) / route.length}%`);
        portal.title = stage === 0 ? `${route[stage]}，再按一次返回工坊` : route[stage];
        status.textContent = portal.title;
      } else {
        portal.style.removeProperty('--journey');
        portal.removeAttribute('title');
        if (active === -1) status.textContent = '已回到工坊。';
      }
    }
    const age = studio.studio_ejection();
    if (age >= 0 && !reduced.matches) {
      const degrees = -1.8 * Math.sin(age / 93) * (1 - age / 900) ** 2;
      device.style.transform = `rotate(${degrees.toFixed(2)}deg)`;
    } else if (device.style.transform) device.style.removeProperty('transform');
    device.toggleAttribute('data-fired', age >= 0);

    const count = studio.studio_boats();
    if (boats !== count) {
      boats = count;
      root.dataset.boats = String(boats);
      status.textContent = `小船下水，海湾里有 ${boats} 艘纸船。`;
      if (!reduced.matches) splashAt = now;
      nextCoast = 0;
    }
    const splash = reduced.matches ? -1 : now - splashAt;
    const rippling = splash >= 0 && splash < 900;
    if (now >= nextCoast) {
      const time = reduced.matches ? 0 : now;
      bay.draw(pixels(studio.studio_coast(time), 220), time, phase, boats, splash);
      nextCoast = now + (reduced.matches ? 10000 : rippling ? 50 : 160);
    }
    const delay = active >= 0 || rippling ? 50 : reduced.matches ? nextSync - now : 125;
    // Keep the render cost inside the frame budget, never replay a missed frame.
    const spare = delay - (performance.now() - stamp);
    timer = window.setTimeout(update, spare > 0 ? Math.ceil(spare) : delay);
  }

  sync(0);
  update();
  screen.onclick = () => update(0);
  screen.disabled = false;
  actions.forEach((button, i) => {
    button.disabled = false;
    button.onclick = () => update(i);
  });
  keys.forEach(button => {
    button.disabled = false;
    button.onclick = () => update(Number(button.dataset.key));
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
  document.querySelectorAll('[data-film]').forEach(button => button.addEventListener('click', resume));
  reduced.addEventListener('change', resume);
  new ResizeObserver(() => { bay.resize(); resume(); }).observe(baySection);
  new IntersectionObserver(([entry]) => {
    visible = entry.isIntersecting;
    resume();
  }).observe(document.querySelector('.stage')!);
  root.dataset.ready = 'true';
}
start().catch(error => {
  root.dataset.ready = 'fallback';
  screen.disabled = true;
  console.warn('工牌加载失败', error);
});
