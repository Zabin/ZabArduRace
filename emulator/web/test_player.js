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

  // The emulated display fades, so two shots are never equal byte for byte:
  // compare which pixels are lit. Returns how many differ, per thousand.
  const differ = (a, b) => page.evaluate(async shots => {
    const [p, q] = await Promise.all(shots.map(async b64 => {
      const im = new Image();
      im.src = 'data:image/png;base64,' + b64;
      await im.decode();
      const c = document.createElement('canvas');
      c.width = im.width; c.height = im.height;
      const g = c.getContext('2d');
      g.drawImage(im, 0, 0);
      return g.getImageData(0, 0, c.width, c.height).data;
    }));
    let n = 0;
    for (let i = 0; i < p.length; i += 4) n += (p[i] > 127) !== (q[i] > 127);
    return n * 4000 / p.length;
  }, [a, b].map(x => x.toString('base64')));

  // The title and the weapon list stay until a button is pressed, so changes
  // there show that the on-screen buttons (B) and the keyboard (A) reach the game.
  await page.waitForTimeout(500);
  const title2 = await canvas.screenshot();
  const b = await page.locator('.btn[data-k=KeyS]').boundingBox();
  await page.mouse.move(b.x + b.width / 2, b.y + b.height / 2);
  await page.mouse.down();
  await page.waitForTimeout(150);
  await page.mouse.up();
  await page.waitForTimeout(500);
  const guide = await snap('web_guide');
  await page.keyboard.press('a', { delay: 150 });
  await page.waitForTimeout(500);
  const back = await canvas.screenshot();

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
  await snap('web_play');

  for (const k of ['ArrowRight', 'ArrowDown', 'ArrowLeft']) {
    await page.keyboard.press(k, { delay: 150 });
    await page.waitForTimeout(250);
  }
  await snap('web_moved');
  const change = { noise: await differ(title, title2), guide: await differ(title2, guide), back: await differ(guide, back), start: await differ(back, intro) };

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

  // Real touches, as on a phone: a long press, a slide, two fingers, and a
  // touch the phone takes away. Nothing may stay held or become selected.
  const phone = await browser.newPage({ viewport: { width: 390, height: 780 }, hasTouch: true, isMobile: true });
  await phone.goto('file://' + page_path);
  await phone.waitForSelector('#loading', { state: 'detached', timeout: 30000 });
  const cdp = await phone.context().newCDPSession(phone);
  const spot = async (sel, id) => { const r = await phone.locator(sel).boundingBox(); return { x: r.x + r.width / 2, y: r.y + r.height / 2, id }; };
  const touch = (type, touchPoints) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints });
  const held = () => phone.evaluate(() => [...document.querySelectorAll('.btn.on')].map(b => b.dataset.k).join() + '/' + getSelection().toString());
  const L = await spot('[data-k=ArrowLeft]', 0), R = await spot('[data-k=ArrowRight]', 0), A = await spot('[data-k=KeyA]', 1);
  const taps = [];
  await touch('touchStart', [L]); await phone.waitForTimeout(900); taps.push(await held());
  await touch('touchMove', [R]); taps.push(await held());
  await touch('touchStart', [R, A]); taps.push(await held());
  await touch('touchEnd', [R]);   // lifts the D-pad finger; A stays held
  taps.push(await held());
  await touch('touchCancel', []); taps.push(await held());
  await touch('touchStart', [L]); await phone.evaluate(() => window.dispatchEvent(new Event('blur'))); taps.push(await held());
  await touch('touchEnd', []); taps.push(await held());
  await phone.close();

  const status = await page.locator('#status').textContent();
  await browser.close();

  const fail = [];
  if (change.noise > 50) fail.push('the title changed with no button pressed');
  if (change.guide < 100) fail.push('on-screen B did not open the weapon list');
  if (change.back < 100) fail.push('keyboard A did not close the weapon list');
  if (change.start < 100) fail.push('keyboard A did not start a race');
  if (!/DustNRust\.hex/.test(status)) fail.push('status does not show the game: ' + status);
  if (pads.join('|') !== 'KeyA|ArrowLeft|ArrowRight|') fail.push('on-screen buttons gave ' + pads.join('|'));
  const want = 'ArrowLeft/|ArrowRight/|ArrowRight,KeyA/|KeyA/|/|/|/';
  if (taps.join('|') !== want) fail.push('touches gave ' + taps.join('|') + '\n  instead of ' + want);
  if (fits.length) fail.push('phone layout: ' + fits.join('; '));
  if (errors.length) fail.push('console errors:\n  ' + errors.join('\n  '));
  if (fail.length) { console.log('FAIL\n' + fail.join('\n') + '\nscreen changes ' + JSON.stringify(change)); process.exit(1); }
  console.log('player test PASSED (status: ' + status.trim() + '; screen changes ' + JSON.stringify(change) + ')');
})().catch(e => { console.log('FAIL', e); process.exit(1); });
