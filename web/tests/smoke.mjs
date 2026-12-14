import assert from 'node:assert/strict';
import { mkdir } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { chromium, webkit } from 'playwright';

const url = process.argv[2] ?? 'http://127.0.0.1:4173/profile-passport/';
const out = new URL('../../out/', import.meta.url);
await mkdir(out, { recursive: true });

async function check(type, width, height) {
  const browser = await type.launch();
  const mobile = width < 768;
  const name = `${type.name()}-${width}`;
  try {
    const page = await browser.newPage({
      viewport: { width, height }, isMobile: mobile, hasTouch: mobile,
      timezoneId: Intl.DateTimeFormat().resolvedOptions().timeZone,
    });
    page.setDefaultTimeout(15000);
    const failures = [], videos = [];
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
    await action(1);
    await wait('action', -1);
    await action(2);
    await press('button[data-action="2"]');
    await wait('action', -1);
    await action(0);
    assert.deepEqual(videos, [], 'Video downloaded before playback');
    for (const id of [0, 1]) {
      await press(`button[data-film="${id}"]`);
      const video = page.locator('dialog[open] video');
      await video.waitFor();
      const src = await video.evaluate(v => v.currentSrc || v.src);
      assert.match(src, /\.mp4($|\?)/i);
      if (await video.evaluate(v => !!v.canPlayType('video/mp4; codecs="avc1.42E01E"'))) {
        await page.waitForFunction(() => document.querySelector('dialog video').currentTime > 0);
      } else {
        assert.ok((await page.request.head(src)).ok(), src);
      }
      await press('dialog button');
      await video.waitFor({ state: 'hidden' });
    }
    if (!mobile) {
      // Simulate a backgrounded page resuming after the 35s device timeout.
      await page.emulateMedia({ reducedMotion: 'reduce' });
      await page.clock.install({ time: new Date(2026, 11, 14, 16, 59, 50) });
      await page.reload();
      await wait('phase', 1);
      await wait('action', -1);
      await page.clock.fastForward(15 * 60 * 1000);
      await page.evaluate(() => document.dispatchEvent(new Event('visibilitychange')));
      await wait('phase', 2);
      await wait('action', -1);
      await action(1);
      await action(1);
      await page.clock.fastForward(3500);
      await wait('action', -1);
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

await Promise.all([check(webkit, 390, 844), check(chromium, 360, 740), check(chromium, 1440, 900)]);
