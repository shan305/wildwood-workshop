import { expect, test } from '@playwright/test';

const saveSlot = 'wildwood-workshop.manual-save';

async function openGlade(page, explorer = 'Fenn') {
  const errors = [];
  page.on('pageerror', (error) => { errors.push(error.message); });
  const wasm = page.waitForResponse((response) => response.url().endsWith('/workshop.wasm'));
  await page.goto('/');
  expect((await wasm).ok()).toBeTruthy();
  await page.getByRole('button', { name: new RegExp(explorer) }).click();
  await expect(page.getByRole('button', { name: 'Save', exact: true })).toBeVisible();
  await expect(page.locator('canvas')).toBeVisible();
  expect(errors).toEqual([]);
}

async function hold(page, key, duration) {
  await page.keyboard.down(key);
  try {
    await page.waitForTimeout(duration);
  } finally {
    await page.keyboard.up(key);
  }
}

async function interact(page, name) {
  const target = page.getByRole('button', { name: 'Interact · ' + name, exact: true });
  await expect(target).toBeVisible();
  await page.keyboard.press('e');
}

async function installSavedPosition(page, { animal = 'fox', x = 0, z = 2.2, bridge = false } = {}) {
  await page.evaluate(({ animal, x, z, bridge, saveSlot }) => {
    const source = [
      'WILDWOOD 1',
      'world fernlight-1',
      'animal ' + animal,
      'position ' + x + ' ' + z + ' 0',
      'samples 3 cedar maple willow',
      bridge ? 'completed 1 bridge' : 'completed 0',
      'discovered 4 bridge-post cedar maple willow',
      '',
    ].join('\n');
    localStorage.setItem(saveSlot, JSON.stringify({ source, savedAt: new Date().toISOString() }));
  }, { animal, x, z, bridge, saveSlot });
  await page.reload();
  await page.getByRole('button', { name: 'Continue saved adventure' }).click();
  await expect(page.getByRole('button', { name: 'Save', exact: true })).toBeVisible();
}

test('starts a real WebGL scene and moves from the trailhead into range of a sign', async ({ page }) => {
  await openGlade(page);
  await expect(page.getByText('Find the board bundles · 0 of 3')).toBeVisible();
  await hold(page, 'w', 550);
  await interact(page, 'Trailhead');
  await expect(page.getByRole('status').filter({ hasText: 'Follow the posts' })).toBeVisible();
  await page.keyboard.press('j');
  const journal = page.getByRole('dialog', { name: 'Field journal' });
  await expect(journal.getByText('Trailhead', { exact: true })).toBeVisible();
  await expect(journal.getByText('0 of 3 bundles')).toBeVisible();
  await expect(journal.getByText('South bank · Near Trailhead')).toBeVisible();
  await page.keyboard.press('Escape');
  await expect(journal).toBeHidden();
  await page.getByRole('button', { name: 'Save', exact: true }).click();
  await expect(page.getByText('Adventure saved')).toBeVisible();
  await page.reload();
  await page.getByRole('button', { name: 'Continue saved adventure' }).click();
  await expect(page.getByText('Welcome back')).toBeVisible();
  await expect(page.getByRole('button', { name: 'Interact · Trailhead' })).toBeVisible();
  await page.getByRole('button', { name: 'Journal', exact: true }).click();
  await expect(journal.getByText('Trailhead', { exact: true })).toBeVisible();
});

test('answers a math challenge, opens the bridge, crosses it, and saves progress', async ({ page }) => {
  await openGlade(page);
  await installSavedPosition(page);
  await interact(page, 'Bridge workshop');
  const quiz = page.getByRole('dialog', { name: /3 bundles with 4 boards/ });
  await expect(quiz.getByText('Everyday math')).toBeVisible();
  await quiz.getByRole('button', { name: '7 boards' }).click();
  await expect(quiz.getByText('Count by fours once for each bundle.')).toBeVisible();
  await quiz.getByRole('button', { name: 'Back to exploring' }).click();
  await expect(quiz).toBeHidden();
  await interact(page, 'Bridge workshop');
  await quiz.getByRole('button', { name: '12 boards' }).click();
  await expect(quiz).toBeHidden();
  await expect(page.getByText('Three equal groups of four make twelve boards.')).toBeVisible();
  await hold(page, 'ArrowUp', 1250);
  await expect(page.getByRole('button', { name: 'Interact · North bank' })).toBeVisible();
  await page.getByRole('button', { name: 'Save', exact: true }).click();
  const source = await page.evaluate((slot) => JSON.parse(localStorage.getItem(slot)).source, saveSlot);
  expect(source).toContain('completed 1 bridge');
  const position = source.match(/^position \S+ (\S+) \S+$/m);
  expect(Number(position[1])).toBeLessThan(-2);
});

test('shows the final completion state and both stamps after the animal and science questions', async ({ page }) => {
  await openGlade(page, 'Pip');
  await installSavedPosition(page, { animal: 'rabbit', x: -8, z: -8, bridge: true });
  await interact(page, 'Tracks station');
  await page.getByRole('button', { name: 'Duck', exact: true }).click();
  await expect(page.getByText('You earned the Animal Tracker stamp.')).toBeVisible();
  await page.getByRole('button', { name: 'Save', exact: true }).click();

  // Resume the same validated progress next to the second station.
  await page.evaluate((slot) => {
    const save = JSON.parse(localStorage.getItem(slot));
    save.source = save.source.replace(/^position .*$/m, 'position 6 -11 0');
    localStorage.setItem(slot, JSON.stringify(save));
  }, saveSlot);
  await page.reload();
  await page.getByRole('button', { name: 'Continue saved adventure' }).click();
  await interact(page, 'Pond station');
  await page.getByRole('button', { name: 'Condensation', exact: true }).click();
  await expect(page.getByText('Look for the name of a liquid turning into a gas.')).toBeVisible();
  await page.getByRole('button', { name: 'Evaporation', exact: true }).click();
  await expect(page.getByText('Glade explored!')).toBeVisible();
  await expect(page.getByText('3 / 3 quests')).toBeVisible();
  await page.keyboard.press('j');
  const journal = page.getByRole('dialog', { name: 'Field journal' });
  await expect(journal.getByText('Complete', { exact: true })).toHaveCount(3);
  await expect(journal.getByText('You earned the Water Scientist stamp.')).toBeVisible();
  await expect(journal.getByText('You earned the Animal Tracker stamp.')).toBeVisible();
});

test('camp can return to a run or replace it while retaining its saved slot', async ({ page }) => {
  await openGlade(page);
  await page.getByRole('button', { name: 'Save', exact: true }).click();
  await hold(page, 'ArrowUp', 500);
  await page.getByRole('button', { name: 'Camp', exact: true }).click();
  await page.getByRole('button', { name: /Tansy/ }).click();
  const confirm = page.getByRole('dialog', { name: 'Start a new adventure?' });
  await expect(confirm.getByText('Your current adventure has unsaved progress.')).toBeVisible();
  await confirm.getByRole('button', { name: 'Keep exploring' }).click();
  await page.getByRole('button', { name: 'Return to the glade' }).click();
  await expect(page.getByRole('button', { name: 'Interact · Trailhead' })).toBeVisible();
  await page.getByRole('button', { name: 'Camp', exact: true }).click();
  await page.getByRole('button', { name: /Tansy/ }).click();
  await confirm.getByRole('button', { name: 'Start new adventure' }).click();
  await expect(page.getByRole('button', { name: 'Interact · Trailhead' })).toBeHidden();
  const data = await page.evaluate((slot) => JSON.parse(localStorage.getItem(slot)).source, saveSlot);
  expect(data).toContain('animal fox');
  await page.getByRole('button', { name: 'Save', exact: true }).click();
  const newData = await page.evaluate((slot) => JSON.parse(localStorage.getItem(slot)).source, saveSlot);
  expect(newData).toContain('animal turtle');
});

test('a corrupt save is recoverable from camp', async ({ page }) => {
  await openGlade(page);
  await page.evaluate((slot) => {
    localStorage.setItem(slot, JSON.stringify({ source: 'WILDWOOD 9000', savedAt: new Date().toISOString() }));
  }, saveSlot);
  await page.reload();
  await page.getByRole('button', { name: 'Continue saved adventure' }).click();
  await expect(page.getByText('The save uses an unsupported format.')).toBeVisible();
  await page.getByRole('button', { name: /Pip/ }).click();
  await page.getByRole('button', { name: 'Save', exact: true }).click();
  const data = await page.evaluate((slot) => JSON.parse(localStorage.getItem(slot)).source, saveSlot);
  expect(data).toContain('animal rabbit');
});
