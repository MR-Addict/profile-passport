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
  studio_mood(): number;
  studio_card(): number;
  studio_throw_age(): number;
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
const flip = document.querySelector<HTMLButtonElement>('button[data-action="1"]')!;
const send = document.querySelector<HTMLButtonElement>('button[data-action="3"]')!;
const moodLabel = document.querySelector<HTMLElement>('.mood')!;
const line = document.querySelector<HTMLElement>('.line')!;
const journey = document.querySelector<HTMLElement>('.route')!;
const moods = ['来聊聊', '专注中', '暂时离开', '休息一下'];
const lines = [line.textContent!, '再让我调一下这个细节。', '芽芽，帮我看一下桌子。', '先放下键盘，看会儿海。'];
const route = ['举起工牌', '珊瑚浅湾', '云顶空港', '星环电台', '返回海湾'];
const device = document.querySelector<HTMLElement>('.device')!;
const dialog = document.querySelector('dialog')!;
const player = dialog.querySelector('video')!;
const reduced = matchMedia('(prefers-reduced-motion: reduce)');
const baySection = document.querySelector('#bay')!;
const stageElement = document.querySelector('.stage')!;

document.querySelectorAll<HTMLButtonElement>('[data-film]').forEach(button => {
  button.onclick = () => {
    player.src = [reel, short][Number(button.dataset.film)];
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
  const bay = new Bay(document.querySelector<HTMLCanvasElement>('#sea')!, device);
  // In reduced motion mode render the settled portrait on the first tick.
  let startTime = performance.now() - (reduced.matches ? 1200 : 0);
  let phase = 0, manual: number | null = null;
  let nextSync = 0, nextCoast = 0, active = -2, timer = 0;
  let waypoint = -1, mood = -1, card = false, settleUntil = 0;
  let visible = true, pausedAt: number | null = null;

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
    // A click can arrive just after scrolling back from the films, before
    // IntersectionObserver has reported that the controls are visible again.
    const pending = !visible && action !== undefined ? stageElement.getBoundingClientRect() : null;
    const clickedInView = pending && pending.top < innerHeight && pending.bottom > 0;
    if (document.hidden || (!visible && !clickedInView) || dialog.open) {
      pausedAt ??= stamp;
      return;
    }
    // Freeze the current action offscreen. The badge clock still follows local time.
    if (pausedAt !== null) {
      startTime += stamp - pausedAt;
      pausedAt = null;
    }
    const now = Math.floor(stamp - startTime);
    if (now >= nextSync) sync(now);
    if (action !== undefined) {
      studio.studio_action(now, action);
      // Keep ticking through short transitions even with ambient motion disabled.
      settleUntil = now + (action === 2 && card ? 850 : 0);
    }
    const dirty = studio.studio_tick(now);
    if (dirty) {
      const first = dirty >>> 16, end = dirty & 0xffff;
      ctx.putImageData(frame, 0, 0, 0, first, frame.width, end - first);
    }

    const current = studio.studio_active();
    const nextMood = studio.studio_mood(), nextCard = !!studio.studio_card();
    const stage = studio.studio_portal_stage();
    if (active !== current || nextMood !== mood || nextCard !== card || waypoint !== stage) {
      active = current;
      mood = nextMood;
      card = nextCard;
      waypoint = stage;
      root.dataset.action = String(active);
      root.dataset.mood = String(mood);
      root.dataset.card = String(card);
      const travelling = stage >= 0;
      moodLabel.textContent = travelling ? '旅行中' : moods[mood];
      line.textContent = travelling ? route[stage] : card ? '在 GitHub 找我吧。'
        : active === 2 ? '嗨！我也看到你啦。' : active === 3 ? '让纸飞机替我问好。' : lines[mood];
      screen.setAttribute('aria-label', travelling ? '结束旅行' : card
        ? 'Cael，软件工程师。写代码也画电路板。问我乒乓球怎么当像素。轻点头像亮灯。'
        : '和 Cael 打招呼');
      flip.setAttribute('aria-pressed', String(card));
      flip.querySelector('span')!.textContent = travelling ? '回海湾' : card ? '翻回来' : '翻名片';
      send.querySelector('span')!.textContent = active === 3 ? '纸飞机飞来啦' : '送一架纸飞机';
      journey.style.setProperty('--journey', `${100 * (stage + 1) / route.length}%`);
    }
    const age = studio.studio_throw_age();
    if (age >= 0 && age < 900 && !reduced.matches) {
      const degrees = -1.8 * Math.sin(age / 93) * (1 - age / 900) ** 2;
      device.style.transform = `rotate(${degrees.toFixed(2)}deg)`;
    } else if (device.style.transform) device.style.removeProperty('transform');
    device.toggleAttribute('data-fired', age >= 0);
    if (now >= nextCoast) {
      const time = reduced.matches ? 0 : now;
      bay.draw(pixels(studio.studio_coast(time), 220), time, phase);
      nextCoast = now + (reduced.matches ? 10000 : 160);
    }
    // Process the click once. Only the observer can restart the animation
    // loop, in case the visitor has already scrolled away again.
    if (!visible) { pausedAt = stamp; return; }
    const delay = active >= 0 || now < settleUntil ? 50 : reduced.matches ? nextSync - now : 125;
    // Keep the render cost inside the frame budget, never replay a missed frame.
    const spare = delay - (performance.now() - stamp);
    timer = window.setTimeout(update, spare > 0 ? Math.ceil(spare) : delay);
  }

  sync(0);
  update();
  screen.onclick = event => {
    // The perforation separates the interactive card from the QR code and links.
    if (card && event.detail) {
      const rect = screen.getBoundingClientRect();
      if (event.clientY > rect.top + rect.height * 186 / 320) return;
    }
    update(waypoint >= 0 ? 1 : 2);
  };
  screen.disabled = false;
  actions.forEach(button => {
    button.disabled = false;
    button.onclick = () => update(Number(button.dataset.action));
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
  }).observe(stageElement);
  root.dataset.ready = 'true';
}
start().catch(error => {
  root.dataset.ready = 'fallback';
  screen.disabled = true;
  console.warn('工牌加载失败', error);
});
