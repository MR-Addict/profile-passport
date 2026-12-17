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
  const press = (now, action) => {
    s.studio_action(now, action);
    s.studio_tick(now);
    assert.equal(s.studio_completed(), 0, 'Visitor input cannot award a completion');
  };
  assert.equal(s.studio_tick(0), 320);
  assert.equal(s.studio_tick(1), 0);
  s.studio_tick(1300);
  const dirty = s.studio_tick(1450);
  assert.ok((dirty & 65535) - (dirty >>> 16) > 0 && (dirty & 65535) < 320);
  for (const t of [1500, 1700, 1900]) press(t, 2);
  assert.equal(s.studio_active(), 2, 'Front taps greet even in a burst');
  for (let i = 1; i <= 4; i++) {
    press(3800 + i * 100, 0);
    assert.equal(s.studio_mood(), i % 4);
  }
  press(4400, 1);
  assert.equal(s.studio_card(), 1);
  s.studio_tick(4759);
  assert.equal(s.studio_active(), 1);
  s.studio_tick(4760);
  assert.equal(s.studio_active(), -1);
  press(4800, 0);
  assert.equal(s.studio_card(), 0);
  assert.equal(s.studio_mood(), 1);

  press(5300, 1);
  press(5800, 3);
  assert.equal(s.studio_card(), 0);
  assert.equal(s.studio_active(), 3);
  press(6500, 3);
  s.studio_tick(6899);
  assert.equal(s.studio_throw_age(), -1);
  s.studio_tick(6900);
  assert.equal(s.studio_throw_age(), 0, 'A second press cannot rewind the greeting');
  s.studio_tick(8999);
  assert.equal(s.studio_active(), 3);
  s.studio_tick(9000);
  assert.equal(s.studio_active(), -1);
  assert.equal(s.studio_completed(), 0);
  console.log('PASS WASM row ranges, mood cycle, two-sided card, greeting and social flight');

  const start = 14000, boundaries = [0, 1950, 3850, 5750, 7650, 8600];
  const scenes = new Set();
  press(10000, 1);
  s.studio_sync(11000, 1797206400 + 14 * 3600, 0);
  // One isolated tap, then three releases at the exact 800 ms boundary.
  for (const at of [start - 2401, start - 1600, start - 800]) {
    press(at, 2);
    assert.equal(s.studio_card(), 1);
    assert.equal(s.studio_portal_stage(), -1);
  }
  press(start, 2);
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
    assert.equal(s.studio_active(), 4);
    assert.equal(s.studio_completed(), 0);
  }
  assert.equal(scenes.size, 5, 'The portal must render a distinct frame at every stop');
  s.studio_tick(start + 8600);
  assert.equal(s.studio_active(), -1);
  assert.equal(s.studio_portal_stage(), -1);
  assert.equal(s.studio_card(), 0);
  press(23000, 1);
  for (const at of [23500, 23700, 23900]) press(at, 2);
  s.studio_tick(30000);
  assert.equal(s.studio_portal_stage(), 3);
  press(30001, 1);
  assert.equal(s.studio_active(), -1);
  assert.equal(s.studio_portal_stage(), -1);
  assert.equal(s.studio_card(), 0);
  console.log('PASS WASM hidden journey, clock sync, automatic and early return');
}

async function checkProfile(page) {
  const projects = [
    'https://mote.cael.top/',
    'https://github.com/MR-Addict/homekit-devices',
    'https://github.com/MR-Addict/WS2812-LED-Ping-Pong-Board',
  ];
  assert.match(await page.title(), /Cael.*软件工程师/);
  assert.match(await page.locator('.profession').innerText(), /软件工程师.*写系统.*硬件/);
  assert.deepEqual(await page.locator('.topnav a').evaluateAll(links => links.map(a => a.getAttribute('href'))),
    ['#works', 'https://mote.cael.top', 'https://github.com/MR-Addict']);
  assert.equal(await page.locator('.down').getAttribute('href'), '#capabilities');
  assert.deepEqual(await page.locator('#works a').evaluateAll(links => links.map(a => a.href)), projects);
  const images = page.locator('#works img');
  assert.equal(await images.count(), projects.length);
  assert.deepEqual(await images.evaluateAll(nodes => Promise.all(nodes.map(async img => {
    await img.decode();
    return [img.complete, img.naturalWidth > 0];
  }))), projects.map(() => [true, true]));
  const works = await page.locator('#works').innerText();
  assert.match(works, /微境工坊/);
  assert.match(works, /HomeKit 生态/);
  assert.match(works, /135 颗乒乓球/);
  const capabilities = page.locator('#capabilities');
  assert.equal(await capabilities.locator('.capability').count(), 3);
  const capabilityText = await capabilities.innerText();
  assert.match(capabilityText, /软硬件一体与嵌入式/);
  assert.match(capabilityText, /ESP32 固件.*BLE 安全协议.*双分区 OTA/);
  assert.match(capabilityText, /跨端客户端与图形交互/);
  assert.match(capabilityText, /C\+\+ \/ WebAssembly/);
  assert.match(capabilityText, /AI 工作流与工程化落地/);
  assert.match(await page.locator('#story').innerText(), /较真.*贪玩/);
  assert.equal(await page.locator('a[href^="mailto:"]').count(), 0);
  assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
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
    const action = id => press(`button[data-action="${id}"]`);
    const trip = async () => {
      await action(1);
      await wait('card', true);
      await wait('action', -1);
      for (let i = 0; i < 3; i++) await press('.screen');
      await wait('action', 4);
    };
    await page.goto(url);
    await wait('ready', true);
    await wait('action', -1);
    await checkProfile(page);
    const intro = await page.locator('.profession').innerText();
    if (mobile) {
      for (const [w, h] of [[320, 568], [390, 844], [430, 932], [768, 1024], [width, height]]) {
        await page.setViewportSize({ width: w, height: h });
        const layout = await page.evaluate(() => {
          const rect = selector => document.querySelector(selector).getBoundingClientRect();
          const title = document.createRange();
          title.selectNodeContents(document.querySelector('#works-heading'));
          const columns = getComputedStyle(document.querySelector('.capabilities-grid')).gridTemplateColumns.split(' ').length;
          return [
            document.documentElement.scrollWidth <= innerWidth,
            rect('.send').bottom <= rect('.daylight').top,
            rect('.daylight').bottom <= rect('.down').top,
            title.getClientRects().length === 1,
            columns === 1,
            rect('.topnav').right <= innerWidth && rect('.topnav').left >= rect('.brand').right,
          ];
        });
        assert.deepEqual(layout, [true, true, true, true, true, true], type.name() + ' ' + w + 'px layout');
      }
    } else {
      for (const [w, h] of [[1280, 800], [1440, 900]]) {
        await page.setViewportSize({ width: w, height: h });
        const layout = await page.evaluate(() => {
          const rect = selector => document.querySelector(selector).getBoundingClientRect();
          const columns = getComputedStyle(document.querySelector('.capabilities-grid')).gridTemplateColumns.split(' ').length;
          return [
            document.documentElement.scrollWidth <= innerWidth,
            columns === 3,
            rect('.topnav').right <= innerWidth,
            rect('.daylight').right <= rect('.topnav').left,
          ];
        });
        assert.deepEqual(layout, [true, true, true, true], type.name() + ' ' + w + 'px layout');
      }
      await page.setViewportSize({ width, height });
    }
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
    assert.equal(await page.locator('.github').getAttribute('href'), 'https://github.com/MR-Addict');
    assert.equal(await page.locator('.source').getAttribute('href'), 'https://github.com/MR-Addict/profile-passport');
    assert.equal(await page.locator('.controls button:visible').count(), 3);
    assert.doesNotMatch(await page.locator('body').innerText(), /无限工牌|退出穿越|HOLD|船队/);
    await press('#badge');
    await wait('action', 2);
    await wait('action', -1);
    await action(2);
    await wait('action', 2);
    await press('button[data-key="1"]');
    await wait('card', true);
    await wait('action', -1);
    assert.equal(await page.locator('.controls .profile').getAttribute('href'), 'https://github.com/MR-Addict');
    assert.match(await page.locator('.screen').getAttribute('aria-label'), /软件工程师.*乒乓球/);
    assert.equal(await page.locator('.profession').innerText(), intro);
    assert.ok(await page.locator('.profile').isVisible() && await page.locator('.source').isVisible());
    await page.screenshot({ path: fileURLToPath(new URL(`web-${name}-card.png`, out)) });
    await press('button[data-key="0"]');
    await wait('card', false);
    for (const [i, mood] of ['专注中', '暂时离开', '休息一下', '来聊聊'].entries()) {
      if (i) await action(0);
      await wait('mood', (i + 1) % 4);
      assert.equal(await page.locator('.mood').textContent(), mood);
      assert.equal(await page.locator('.profession').innerText(), intro);
      assert.equal(await page.locator('.line').textContent(),
        ['再让我调一下这个细节。', '芽芽，帮我看一下桌子。', '先放下键盘，看会儿海。', '最近又在折腾什么？'][i]);
    }
    await action(3);
    await wait('action', 3);
    await page.waitForFunction(() => document.querySelector('.device[data-fired]')?.style.transform);
    await wait('action', -1);
    assert.ok(await page.evaluate(() => window.framesDrawn.partial > 0), 'Expected partial badge uploads');
    await trip();
    await press('button[data-key="1"]');
    await wait('action', -1);
    await wait('card', false);
    await action(1);
    await wait('card', true);
    await wait('action', -1);
    for (let i = 0; i < 3; i++) await press('button[data-key="2"]');
    await wait('action', 4);
    await action(1);
    await wait('action', -1);
    assert.deepEqual(videos, [], 'Video downloaded before playback');
    const films = new Set();
    for (const id of [0, 1]) {
      await press(`button[data-film="${id}"]`);
      const video = page.locator('dialog[open] video');
      await video.waitFor();
      assert.equal(await video.evaluate(v => v.muted), true);
      // currentSrc may still point at the previous clip until resource selection.
      const src = await video.evaluate(v => v.src);
      assert.match(src, /\.mp4($|\?)/i);
      assert.ok(src.includes(['CAEL', 'First-Light'][id]), src);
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
    assert.equal(films.size, 2);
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
      // A reload can restore the scroll position at the second film.
      await setStageVisible(true);
      await wait('phase', 1);
      await wait('action', -1);
      await page.clock.fastForward(15 * 60 * 1000);
      await page.evaluate(() => document.dispatchEvent(new Event('visibilitychange')));
      await wait('phase', 2);
      await wait('action', -1);
      await setStageVisible(false);
      // Scroll and click in one turn, before the next intersection callback.
      await page.evaluate(() => {
        window.scrollTo({ top: 0, behavior: 'instant' });
        document.querySelector('button[data-action="3"]').click();
      });
      await wait('action', 3);
      await pauseOffscreen(5000);
      await wait('action', 3);
      await page.clock.fastForward(1200);
      assert.equal(await page.locator('.device').evaluate(node => node.style.transform), '');
      await page.clock.fastForward(2300);
      await wait('action', -1);
      await trip();
      assert.equal(await page.locator('.route').evaluate(node => getComputedStyle(node, '::after').content), 'none');
      await page.clock.fastForward(2400);
      await pauseOffscreen(10000);
      await wait('action', 4);
      assert.equal(await page.locator('.line').textContent(), '珊瑚浅湾');
      await page.clock.fastForward(8600);
      await wait('action', -1);
      await wait('card', false);
      await page.route(/\.wasm($|\?)/, route => {
        return route.request().resourceType() === 'script' ? route.continue() : route.abort();
      });
      await page.reload();
      await wait('ready', 'fallback');
      await checkProfile(page);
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
