import assert from 'node:assert/strict';
import { hash } from 'node:crypto';
import { mkdir, readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { chromium, webkit } from 'playwright';

const url = process.argv[2] ?? 'http://127.0.0.1:4173/profile-passport/';
const out = new URL('../../out/', import.meta.url);
await mkdir(out, { recursive: true });

// Exercise the same compiled engine as the preview, including exact cue
// boundaries that real browser timers can skip under load.
async function checkEngine() {
  const { instance } = await WebAssembly.instantiate(await readFile(new URL('../generated/studio.wasm', import.meta.url)));
  const s = instance.exports;
  s._initialize();
  s.studio_init();
  s.studio_sync(0, 1797206400, 0);
  const boats = s.studio_boats();
  assert.equal(s.studio_tick(0), 320);
  assert.equal(s.studio_tick(1), 0);
  s.studio_tick(1300);
  const dirty = s.studio_tick(1400);
  assert.ok((dirty & 65535) - (dirty >>> 16) > 0 && (dirty & 65535) < 320);
  s.studio_action(1500, 1);
  s.studio_tick(3799);
  assert.equal(s.studio_ejection(), -1);
  s.studio_tick(3800);
  assert.equal(s.studio_ejection(), 0);
  s.studio_action(4399, 2);
  s.studio_tick(4400);
  assert.equal(s.studio_boats(), boats, 'An interrupted flight cannot add a boat');
  s.studio_action(4500, 1);
  s.studio_action(6000, 1);
  s.studio_tick(7399);
  assert.equal(s.studio_boats(), boats);
  s.studio_tick(7400);
  assert.equal(s.studio_boats(), boats + 1, 'A repeated click cannot rewind a flight');
  s.studio_tick(7900);
  assert.equal(s.studio_boats(), boats + 1);
  s.studio_action(8000, 1);
  s.studio_action(11500, 0);
  s.studio_tick(11501);
  assert.equal(s.studio_boats(), boats + 2, 'A late frame cannot lose a landing');
  console.log('PASS WASM row ranges, ejection, landing, interruption and burst handling');

  const start = 12000, boundaries = [0, 1950, 3850, 5750, 7650, 8600];
  const scenes = new Set();
  assert.equal(s.studio_portal_stage(), -1);
  s.studio_sync(start, 1797206400 + 14 * 3600, 0);
  s.studio_action(start, 2);
  for (let i = 0; i < boundaries.length - 1; i++) {
    const at = start + boundaries[i];
    s.studio_tick(at);
    assert.equal(s.studio_portal_stage(), i);
    // Change to nighttime in the middle of the trip without restarting it.
    if (i === 2) s.studio_sync(at + 100, 1797206400 + 22 * 3600, 0);
    assert.ok(s.studio_tick(at + 600));
    const frame = new Uint8Array(s.memory.buffer, s.studio_frame(), 240 * 320 * 4);
    scenes.add(hash('sha256', frame));
    s.studio_tick(start + boundaries[i + 1] - 1);
    assert.equal(s.studio_portal_stage(), i);
    assert.equal(s.studio_active(), 2);
    assert.equal(s.studio_boats(), boats + 2);
  }
  assert.equal(scenes.size, 5, 'The portal must render a distinct frame at every stop');
  s.studio_tick(start + 8600);
  assert.equal(s.studio_active(), -1);
  assert.equal(s.studio_portal_stage(), -1);
  s.studio_action(21000, 2);
  s.studio_tick(27100);
  assert.equal(s.studio_portal_stage(), 3);
  s.studio_action(27101, 2);
  s.studio_tick(27101);
  assert.equal(s.studio_active(), -1);
  assert.equal(s.studio_portal_stage(), -1);
  assert.equal(s.studio_boats(), boats + 2);
  console.log('PASS WASM portal stage boundaries, clock sync, return, instant exit and unchanged boat count');
}

async function check(type, width, height) {
  const browser = await type.launch();
  const mobile = width < 768;
  const name = `${type.name()}-${width}`;
  try {
    const page = await browser.newPage({
      viewport: { width, height }, isMobile: mobile, hasTouch: mobile, reducedMotion: 'no-preference',
      timezoneId: Intl.DateTimeFormat().resolvedOptions().timeZone,
    });
    page.setDefaultTimeout(15000);
    const failures = [], videos = [];
    await page.addInitScript(() => {
      const put = CanvasRenderingContext2D.prototype.putImageData;
      window.framesDrawn = { total: 0, partial: 0 };
      CanvasRenderingContext2D.prototype.putImageData = function (...args) {
        window.framesDrawn.total++;
        if (this.canvas.id === 'badge' && args.length === 7 && args[6] < 320) window.framesDrawn.partial++;
        return put.apply(this, args);
      };
    });
    page.on('pageerror', err => failures.push(err.message));
    page.on('response', res => {
      if (res.status() >= 400) failures.push(`${res.status()} ${res.url()}`);
    });
    page.on('request', req => {
      // Vite's dev server imports the URL as a tiny JS module before playback.
      if (req.resourceType() !== 'script' && /\.mp4($|\?)/i.test(req.url())) videos.push(req.url());
    });
    const wait = (key, value) => page.locator(`html[data-${key}="${value}"]`).waitFor();
    const press = selector => mobile ? page.tap(selector) : page.click(selector);
    const action = async id => {
      await press(`button[data-action="${id}"]`);
      await wait('action', id);
    };
    const portal = page.locator('button[data-action="2"]');
    const portalKey = page.locator('button[data-key="2"]');
    const journey = () => portal.evaluate(node => node.style.getPropertyValue('--journey'));
    await page.goto(url);
    await wait('ready', true);
    await wait('action', -1);
    assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), name);
    const license = await page.locator('footer a[href$="font-license.txt"]').evaluate(a => a.href);
    assert.equal(license, new URL('font-license.txt', page.url()).href);
    assert.match(await (await page.request.get(license)).text(), /SIL OPEN FONT LICENSE/);
    const colors = new Set();
    for (const phase of [0, 1, 3, 2]) {
      await press(`button[data-phase="${phase}"]`);
      await wait('phase', phase);
      const sky = await page.waitForFunction(seen => {
        const ctx = document.querySelector('#badge').getContext('2d');
        const color = ctx.getImageData(120, 6, 1, 1).data.join();
        return !seen.includes(color) && color;
      }, [...colors]);
      colors.add(await sky.jsonValue());
      if (!mobile || phase === 2) await page.screenshot({
        path: fileURLToPath(new URL(`web-${name}-${phase}.png`, out)), fullPage: true,
      });
    }
    assert.equal(colors.size, 4, 'Expected four different sky colors on the badge');
    await press('#badge');
    await wait('action', 0);
    await wait('action', -1);
    const initial = Number(await page.locator('html').getAttribute('data-boats'));
    await press('button[data-key="1"]');
    await wait('action', 1);
    await press('button[data-key="2"]');
    await wait('action', 2);
    assert.equal(await portalKey.getAttribute('aria-pressed'), 'true');
    assert.equal(await portal.locator('span').textContent(), '退出穿越');
    await wait('boats', initial);
    await press('button[data-key="0"]');
    await wait('action', 0);
    assert.equal(await journey(), '');
    await action(1);
    await wait('boats', initial);
    await page.waitForFunction(() => document.querySelector('.device[data-fired]')?.style.transform);
    await wait('boats', initial + 1);
    await wait('action', -1);
    assert.ok(await page.evaluate(() => window.framesDrawn.partial > 0), 'Expected partial badge uploads');
    const controlWidth = () => page.locator('.controls').evaluate(node => node.offsetWidth);
    const originalWidth = await controlWidth();
    await action(2);
    assert.equal(await portal.getAttribute('aria-pressed'), 'true');
    assert.equal(await journey(), '20%');
    assert.notEqual(await portal.evaluate(node => getComputedStyle(node, '::after').content), 'none');
    assert.equal(await controlWidth(), originalWidth, 'Portal controls must keep their width');
    await press('button[data-action="2"]');
    await wait('action', -1);
    assert.equal(await portal.locator('span').textContent(), '无限工牌');
    assert.equal(await portalKey.getAttribute('aria-pressed'), 'false');
    assert.equal(await journey(), '');
    await wait('boats', initial + 1);
    await action(0);
    assert.deepEqual(videos, [], 'Video downloaded before playback');
    const films = new Set();
    for (const id of [2, 0, 1]) {
      await press(`button[data-film="${id}"]`);
      const video = page.locator('dialog[open] video');
      await video.waitFor();
      assert.equal(await video.evaluate(v => v.muted), true);
      // currentSrc may still point at the previous clip until resource selection.
      const src = await video.evaluate(v => v.src);
      assert.match(src, /\.mp4($|\?)/i);
      assert.ok(src.includes(['First-Light', 'CAEL', 'Mechanics'][id]), src);
      films.add(src);
      if (await video.evaluate(v => !!v.canPlayType('video/mp4; codecs="avc1.42E01E"'))) {
        await page.waitForFunction(url => {
          const v = document.querySelector('dialog video');
          return v.currentSrc === url && v.currentTime > 0;
        }, src);
      } else {
        assert.ok((await page.request.head(src)).ok(), src);
      }
      await press('dialog button');
      await video.waitFor({ state: 'hidden' });
    }
    assert.equal(films.size, 3);
    if (!mobile) {
      // Simulate a backgrounded page resuming after the 35s device timeout.
      await page.emulateMedia({ reducedMotion: 'reduce' });
      await page.clock.install({ time: new Date(2026, 11, 14, 16, 59, 50) });
      // Intersection notifications are delivered by the browser's compositor,
      // independently of the emulated JS clock. Wait for the same boundary
      // observed by the application before advancing the clock.
      const setStageVisible = visible => page.evaluate(show => new Promise(resolve => {
        const observer = new IntersectionObserver(entries => {
          if (entries.at(-1).isIntersecting === show) {
            observer.disconnect();
            resolve();
          }
        });
        observer.observe(document.querySelector('.stage'));
        window.scrollTo({top: show ? 0 : document.body.scrollHeight, behavior: 'instant'});
      }), visible);
      const pauseOffscreen = async duration => {
        await setStageVisible(false);
        const drawn = await page.evaluate(() => window.framesDrawn.total);
        await page.clock.fastForward(duration);
        assert.equal(await page.evaluate(() => window.framesDrawn.total), drawn, 'Offscreen animation still running');
        await setStageVisible(true);
        await page.clock.runFor(200);
      };
      await page.reload();
      await wait('phase', 1);
      await wait('action', -1);
      await page.clock.fastForward(15 * 60 * 1000);
      await page.evaluate(() => document.dispatchEvent(new Event('visibilitychange')));
      await wait('phase', 2);
      await wait('action', -1);
      await action(1);
      await action(1);
      await page.clock.fastForward(2400);
      assert.equal(await page.locator('.device').evaluate(node => node.style.transform), '');
      await wait('boats', initial);
      await page.clock.fastForward(1100);
      await wait('boats', initial + 1);
      await wait('action', -1);
      await action(1);
      await pauseOffscreen(5000);
      await wait('action', 1);
      await wait('boats', initial + 1);
      await page.clock.fastForward(3400);
      await wait('boats', initial + 2);
      await action(2);
      assert.equal(await portal.evaluate(node => getComputedStyle(node, '::after').content), 'none');
      await page.clock.fastForward(2400);
      assert.equal(await journey(), '40%');
      await pauseOffscreen(10000);
      await wait('action', 2);
      assert.equal(await page.locator('#flight-status').textContent(), '珊瑚浅湾');
      await page.clock.fastForward(8600);
      await wait('action', -1);
      assert.equal(await journey(), '');
      assert.equal(await portal.getAttribute('aria-pressed'), 'false');
      await wait('boats', initial + 2);
      await page.route(/\.wasm($|\?)/, route => {
        return route.request().resourceType() === 'script' ? route.continue() : route.abort();
      });
      await page.reload();
      await wait('ready', 'fallback');
      await press('button[data-film="0"]');
      await page.locator('dialog[open] video').waitFor();
    }
    assert.deepEqual(failures, []);
    console.log(`PASS ${name}`);
  } finally {
    await browser.close();
  }
}

await checkEngine();
await Promise.all([check(webkit, 390, 844), check(chromium, 360, 740), check(chromium, 1440, 900)]);
