// Smoke test for the bundled browser player in headless Chromium.
//   node emulator/web/test_player.js build/web/dustnrust-emulator.html [shots_dir]
// Boots the page, waits for the game's title screen, starts a run with the
// keyboard, holds the on-screen A button, steers with the arrow keys, and fails on console errors or if the screen doesn't change.
const { chromium } = require('playwright');
const path = require('path');

(async () => {
  const page_path = path.resolve(process.argv[2] || 'build/web/dustnrust-emulator.html');
  const shots = path.resolve(process.argv[3] || 'build/shots');
  const browser = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] });
  const page = await browser.newPage({ viewport: { width: 1100, height: 760 } });
  const errors = [];
  page.on('console', m => { if (m.type() === 'error') errors.push(m.text()); });
  page.on('pageerror', e => errors.push(String(e)));

  await page.goto('file://' + page_path);
  await page.waitForSelector('#loading', { state: 'detached', timeout: 30000 });
  const canvas = page.locator('#canvas');
  await canvas.click();

  const snap = async name => {
    await page.screenshot({ path: path.join(shots, name + '.png') });
    return canvas.screenshot();
  };

  // Arduboy2 boot logo: headless Chromium can run the emulator slower than
  // real time, so wait for the screen to settle on the title, not a fixed time.
  await page.waitForTimeout(3500);
  let prev = await canvas.screenshot();
  for (let i = 0; i < 40; i++) {
    await page.waitForTimeout(500);
    const cur = await canvas.screenshot();
    if (cur.equals(prev)) break;
    prev = cur;
  }
  const title = await snap('web_title');

  await page.keyboard.press('a', { delay: 150 }); // START (held long enough for a frame)
  await page.waitForTimeout(500);               // the countdown
  const intro = await snap('web_intro');

  // The on-screen A button, held through the start of the race.
  const at = async sel => { const r = await page.locator(sel).boundingBox(); return [r.x + r.width / 2, r.y + r.height / 2]; };
  const on = () => page.evaluate(() => [...document.querySelectorAll('.btn.on')].map(b => b.dataset.k).join());
  const pads = [];
  await page.mouse.move(...await at('[data-k=KeyA]'));
  await page.mouse.down();
  pads.push(await on());
  await page.waitForTimeout(150);
  await page.mouse.up();
  // One press that slides from left to right across the D-pad.
  await page.mouse.move(...await at('[data-k=ArrowLeft]'));
  await page.mouse.down();
  pads.push(await on());
  await page.mouse.move(...await at('[data-k=ArrowRight]'));
  pads.push(await on());
  await page.mouse.up();
  pads.push(await on());
  await page.waitForTimeout(800);
  const play = await snap('web_play');

  for (const k of ['ArrowRight', 'ArrowDown', 'ArrowLeft']) {
    await page.keyboard.press(k, { delay: 150 });
    await page.waitForTimeout(250);
  }
  const moved = await snap('web_moved');

  // Phone layouts: everything in view and nothing wider than the screen.
  const fits = [];
  for (const [name, width, height] of [['portrait', 390, 780], ['landscape', 780, 360]]) {
    await page.setViewportSize({ width, height });
    await page.waitForTimeout(400);
    await snap('web_' + name);
    const bad = await page.evaluate(() => {
      const out = [...document.querySelectorAll('#screen,.dpad,.ab')].filter(e => {
        const r = e.getBoundingClientRect();
        return r.left < 0 || r.top < 0 || r.right > innerWidth || r.bottom > innerHeight;
      }).map(e => e.id || e.className);
      if (document.documentElement.scrollWidth > innerWidth) out.push('page too wide');
      return out.join();
    });
    if (bad) fits.push(name + ': ' + bad);
  }

  const status = await page.locator('#status').textContent();
  await browser.close();

  const fail = [];
  if (title.equals(intro)) fail.push('keyboard A did not change the screen');
  if (intro.equals(play)) fail.push('on-screen A did not change the screen');
  if (play.equals(moved)) fail.push('arrow keys did not change the screen');
  if (!/DustNRust\.hex/.test(status)) fail.push('status does not show the game: ' + status);
  if (pads.join('|') !== 'KeyA|ArrowLeft|ArrowRight|') fail.push('on-screen buttons gave ' + pads.join('|'));
  if (fits.length) fail.push('phone layout: ' + fits.join('; '));
  if (errors.length) fail.push('console errors:\n  ' + errors.join('\n  '));
  if (fail.length) { console.log('FAIL\n' + fail.join('\n')); process.exit(1); }
  console.log('player test PASSED (status: ' + status.trim() + ')');
})().catch(e => { console.log('FAIL', e); process.exit(1); });
