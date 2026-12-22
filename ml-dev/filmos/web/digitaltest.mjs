// Run after web/build.sh. Exercise the actual 60D UI and its in-memory card.
import assert from 'node:assert/strict';
import { mkdir, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { serve, browser } from './pageserve.mjs';

const server = await serve(process.argv[2] || 'site');
const url = 'http://127.0.0.1:' + server.address().port + '/?camera=';
const b = await browser();
const page = await b.newPage({ locale: 'en-US', viewport: {width: 1440, height: 1000} });
const errors = [];
page.on('pageerror', e => errors.push(e.message));
const tap = async (...keys) => {
  for (const k of keys) {
    const opening = k === 'Delete' && !await page.evaluate(() => mfilm.ui);
    await page.keyboard.press(k);
    if (opening) await page.waitForFunction(() => mfilm.ex.web_ui_ready());
    else await page.waitForTimeout(550);
  }
};
const capture = async name => {
  if (!process.env.FOS_SCREEN_DIR) return;
  await mkdir(process.env.FOS_SCREEN_DIR, {recursive: true});
  await page.waitForTimeout(700);
  const png = await page.evaluate(() => document.querySelector('.screen .fos').toDataURL());
  await writeFile(join(process.env.FOS_SCREEN_DIR, name + '.png'), Buffer.from(png.split(',')[1], 'base64'));
};
const roll = () => page.evaluate(() => window.mfilm.roll);
const shoot = async n => {
  for (let i = 0; i < n; i++) assert.equal(await page.evaluate(() => window.mfilm.fire()), 'shot');
};
const filmMode = async () => tap('Delete', 'i', ...Array(4).fill('ArrowDown'));
const start = async model => {
  await page.goto(url + model);
  await page.waitForSelector('.loading.gone', {state: 'attached'});
  await page.waitForTimeout(3500);
  await page.evaluate(() => {
    const m = window.mfilm;
    m.ex.web_dev_pace(0);
    m.addEventListener('finished', () => window.finished = true);
    m.addEventListener('developing', e => { if (!e.detail.a) window.done = true; });
  });
};
try {
  await start('60d');
  await filmMode();
  await tap('ArrowRight', 'ArrowRight', 'm', 'ArrowDown', 'Enter');
  const at = await page.evaluate(async () => (await (await fetch('fos/films.json')).json())[0].films.findIndex(f => f.key === 'gold200'));
  assert.ok(at >= 0);
  await tap(...Array(at).fill('ArrowRight'), 'i', 'ArrowUp');
  await page.waitForTimeout(850);
  await capture('favorites');
  await tap('Enter');
  await page.waitForFunction(() => !mfilm.ui && mfilm.roll);
  const loaded = await roll();
  assert.deepEqual(loaded, {film: 'gold200', digital: true, number: 1, shot: 0, exposures: 36});
  await shoot(12);
  if (process.env.FOS_SCREEN_DIR) {
    await tap('Delete', 'i');
    for (let n = 0; n < 15; n++) {
      await page.keyboard.press('ArrowDown');
      await page.waitForTimeout(120);
    }
    await capture('about');
    await tap('Delete');
    await page.waitForFunction(() => !mfilm.ui);
  }
  await tap('Delete', 'Enter');
  await capture('active-batch');
  await tap('Enter');
  await capture('confirm');
  await tap('m', 'm', 'm');
  await page.waitForFunction(() => !mfilm.ui);
  assert.deepEqual(await roll(), {...loaded, shot: 12});
  await shoot(24);
  await page.waitForTimeout(1600);
  assert.equal(await page.evaluate(() => !!window.finished || mfilm.ui), false);
  assert.match(await page.locator('.status-text').innerText(), /36\/∞.*new batch/);
  await capture('frame-36');
  await page.evaluate(() => mfilm.setLv(true));
  await shoot(1);
  assert.deepEqual(await roll(), {...loaded, number: 2, shot: 1});
  assert.match(await page.locator('.status-text').innerText(), /002.*1\/∞/);
  await tap('Delete', 'Enter', 'Enter', 'i');
  await capture('batch-two');
  await tap('Enter');
  await page.waitForFunction(() => window.done, null, {timeout: 60000});
  assert.deepEqual(await roll(), {...loaded, number: 3});
  const card = await page.evaluate(() => {
    const c = mfilm.card;
    return {
      logs: [1,2,3].map(n => new TextDecoder().decode(c.read('card/DCIM/100CANON/ROLL_00' + n + '.TXT'))),
      prints: [...c.nodes.keys()].filter(k => /\.JPG$/i.test(k)),
      raws: c.list('card/DCIM/100CANON').filter(k => k.endsWith('.CR2')),
      sheet: !!c.get('card/ML/DARKROOM/R002/SHEET.BMP'),
    };
  });
  assert.ok(card.logs.every(log => log.includes('mode = Digital')));
  assert.deepEqual(card.logs.map(log => (log.match(/\.CR2/g) || []).length), [36, 1, 0]);
  assert.equal(card.prints.length, 1);
  assert.equal(card.raws.length, 37);
  assert.ok(card.sheet);
  console.log('60D Digital passed: pin, cancel, 36/37, Live View, early development, same stock, 37 RAWs.');
  // Switch out of Digital with the same stock loaded. The next roll
  // should use the original 12-frame preference, and keep the old logs.
  await page.evaluate(() => mfilm.half(true));
  await page.waitForFunction(() => !mfilm.ui);
  await page.evaluate(() => mfilm.half(false));
  await filmMode();
  await tap('Enter');
  assert.deepEqual(await roll(), {...loaded, digital: false, number: 4, exposures: 12});
  await tap('ArrowRight', 'ArrowRight');
  assert.deepEqual(await roll(), {...loaded, number: 5});
  await start('eosm');
  await filmMode();
  await tap('ArrowRight', 'ArrowRight');
  assert.equal(await page.evaluate(() => mfilm.ex.web_digital()), 0);
  assert.deepEqual(errors, []);
  console.log('EOS M keeps its two film modes.');
} catch (err) {
  await capture('failure');
  console.error(await roll(), errors);
  throw err;
} finally {
  await b.close();
  server.close();
}
