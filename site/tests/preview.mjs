// Run from the repo root after the web build, with Playwright installed.
import assert from 'node:assert/strict';
import { serve, browser } from '../../ml-dev/filmos/web/pageserve.mjs';

const server = await serve('site');
const url = 'http://127.0.0.1:' + server.address().port + '/';
const b = await browser();
try {
  const page = await b.newPage({ locale: 'en-US' });
  const problems = [];
  page.on('pageerror', (e) => problems.push(e.message));
  page.on('response', (r) => { if (!r.ok() && r.status() !== 304) problems.push(r.url()); });
  for (const [query, model, name, width] of [
    ['', '60d', 'Canon EOS 60D', 1440],
    ['?camera=eosm', 'eosm', 'Canon EOS M', 980],
    ['?camera=missing', '60d', 'Canon EOS 60D', 390],
  ]) {
    await page.setViewportSize({ width, height: 900 });
    await page.goto(url + query);
    await page.waitForSelector('.loading.gone', { state: 'attached' });
    await page.waitForSelector('#films-grid .film', { state: 'attached' });
    assert.equal(await page.locator('#model').inputValue(), model);
    assert.equal(await page.locator('#cam').getAttribute('data-model'), model);
    assert.equal(await page.locator('.model-name').textContent(), name);
    for (const lang of ['en', 'th']) {
      assert.equal(await page.locator('html').getAttribute('lang'), lang);
      const credits = await page.locator('#credits').innerText();
      for (const author of ['@teezyyoxo', 'M-Film', 'HNGSeries', 'Magic Lantern'])
        assert.ok(credits.includes(author));
      assert.equal(await page.locator('main a[href*="install.html"], [data-download], #dl').count(), 0);
      assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
      await page.locator('.lang').click();
    }
  }
  assert.deepEqual(problems, []);
  console.log('60D default, EOS M link, unknown model, both languages and credits passed.');
} finally {
  await b.close();
  server.close();
}
