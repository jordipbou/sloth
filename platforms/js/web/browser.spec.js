import { test, expect } from '@playwright/test';
import { createServer } from './server.js';

if (process.env.SLOTH_CHROMIUM_PATH) {
  test.use({ launchOptions: { executablePath: process.env.SLOTH_CHROMIUM_PATH } });
}

let server;
let base;

test.beforeAll(async () => {
  server = createServer();
  await new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(0, '127.0.0.1', resolve);
  });
  base = 'http://127.0.0.1:' + server.address().port;
});

test.afterAll(async () => {
  if (server) await new Promise((resolve) => server.close(resolve));
});

test('full Forth 2012 suite runs in the browser', async ({ page }) => {
  test.setTimeout(180000);

  const pageErrors = [];
  page.on('pageerror', (e) => pageErrors.push(String(e)));
  page.on('console', (msg) => {
    if (msg.type() === 'error') pageErrors.push(msg.text());
  });

  await page.goto(base + '/platforms/js/web/test.html');
  await page.waitForFunction(() => window.__slothResult, null, { timeout: 180000 });

  const result = await page.evaluate(() => window.__slothResult);

  expect(result.errors, result.text).toBe(0);
  expect(result.failures, result.text).toBe(0);
  expect(result.error, result.text).toBe('');
  expect(result.text).toContain('Forth tests completed');
  expect(result.text).toContain('FP tests finished');
  expect(result.text).toContain('SLOTH-TEST-DONE');
  expect(pageErrors).toEqual([]);
});
