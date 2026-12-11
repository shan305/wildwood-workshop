import { strict as assert } from 'node:assert';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import makeModule from '../public/engine/workshop.mjs';

const world = await readFile(new URL('../../content/glade.world', import.meta.url), 'utf8');
const questions = await readFile(new URL('../../content/glade.questions', import.meta.url), 'utf8');
const wasmBinary = await readFile(new URL('../public/engine/workshop.wasm', import.meta.url));

async function open(worldText = world, questionText = questions) {
  const module = await makeModule({ wasmBinary });
  const call = (name, result, ...args) => module.ccall(
    'ww_' + name,
    result,
    args.map((arg) => typeof arg),
    args,
  );
  const number = (name, ...args) => call(name, 'number', ...args);
  const string = (name) => call(name, 'string');
  const json = (name) => JSON.parse(string(name));
  const initialized = number('init', worldText, questionText);
  return {
    initialized,
    number,
    string,
    json,
    dismiss: () => call('dismiss', null),
  };
}

function waypoint(bridge, targetX, targetZ) {
  for (let step = 0; step < 300; ++step) {
    const { position: [x, z] } = bridge.json('frame');
    const dx = targetX - x;
    const dz = targetZ - z;
    const remaining = Math.hypot(dx, dz);
    if (remaining < 0.02) {
      return;
    }
    const seconds = 0.045;
    const speed = { fox: 6, turtle: 5.4, rabbit: 6.6 }[bridge.json('state').animal];
    const divisor = Math.max(remaining, seconds * speed);
    assert.equal(bridge.number('move', dx / divisor, dz / divisor, seconds), 1);
  }
  assert.fail('Could not reach ' + targetX + ', ' + targetZ);
}

function interact(bridge, expected) {
  assert.equal(bridge.json('frame').nearby, expected);
  assert.equal(bridge.number('interact'), 1);
}

function completeBridge(bridge) {
  waypoint(bridge, -7, 8);
  interact(bridge, 'cedar');
  waypoint(bridge, -6, 2);
  interact(bridge, 'maple');
  waypoint(bridge, 6, 5);
  interact(bridge, 'willow');
  waypoint(bridge, 0, 2.2);
  interact(bridge, 'bridge-post');
  assert.equal(bridge.number('answer', 1), 1);
}

test('the production module exposes valid JSON and initializes consistently', async () => {
  const bridge = await open();
  assert.equal(bridge.initialized, 1);
  const metadata = bridge.json('world');
  assert.deepEqual(metadata.animals.map(({ id }) => id), ['fox', 'rabbit', 'turtle']);
  assert.equal(metadata.name, 'Fernlight Glade');
  assert.deepEqual(metadata.bounds, [-21, -17, 21, 17]);
  assert.deepEqual(bridge.json('frame'), { position: [0, 12], facing: 0, nearby: '' });
  assert.equal(bridge.json('state').animal, '');
  assert.equal(bridge.json('state').challenge, null);
  assert.equal(bridge.string('save'), '');
});

test('invalid content is visible to the host and does not replace a working session', async () => {
  const broken = await open('world|invalid', questions);
  assert.equal(broken.initialized, 0);
  assert.match(broken.string('error'), /world:1: Expected 9 fields/);
  assert.deepEqual(broken.json('state'), {});
  assert.equal(broken.number('move', 1, 0, 0.1), 0);

  const bridge = await open();
  assert.equal(bridge.number('select', 'turtle'), 1);
  assert.equal(bridge.number('init', world, 'bad'), 0);
  assert.match(bridge.string('error'), /questions:1/);
  assert.equal(bridge.json('state').animal, 'turtle');
  assert.equal(bridge.number('init', world, questions), 1);
  assert.equal(bridge.string('error'), '');
  assert.equal(bridge.json('state').animal, '');
});

test('two module instances maintain separate progress', async () => {
  const [first, second] = await Promise.all([open(), open()]);
  assert.equal(first.number('select', 'fox'), 1);
  assert.equal(second.number('select', 'rabbit'), 1);
  waypoint(first, 0, 9);
  interact(first, 'welcome');
  assert.deepEqual(first.json('state').discovered, ['welcome']);
  assert.deepEqual(second.json('state').discovered, []);
  assert.deepEqual(second.json('frame').position, [0, 12]);
  assert.equal(first.json('state').animal, 'fox');
  assert.equal(second.json('state').animal, 'rabbit');
});

test('the WebAssembly API sends clues and validates answers before unlocking barriers', async () => {
  const bridge = await open();
  assert.equal(bridge.number('select', 'fox'), 1);
  waypoint(bridge, 0, 2.2);
  interact(bridge, 'bridge-post');
  assert.match(bridge.json('state').notice.text, /0 of 3/);
  assert.equal(bridge.json('state').challenge, null);
  waypoint(bridge, -7, 8);
  interact(bridge, 'cedar');
  waypoint(bridge, -6, 2);
  interact(bridge, 'maple');
  waypoint(bridge, 6, 5);
  interact(bridge, 'willow');
  waypoint(bridge, 0, 2.2);
  interact(bridge, 'bridge-post');
  const challenge = bridge.json('state').challenge;
  assert.deepEqual(Object.keys(challenge), ['id', 'topic', 'prompt', 'choices']);
  assert.deepEqual(challenge.choices, ['7 boards', '12 boards', '16 boards']);
  assert.equal(bridge.number('answer', -1), 0);
  assert.equal(bridge.number('answer', 3), 0);
  assert.equal(bridge.number('answer', 0), 0);
  assert.match(bridge.json('state').notice.text, /Count by fours/);
  assert.deepEqual(bridge.json('state').open, []);
  assert.equal(bridge.number('move', 0, -1, 0.1), 0);
  bridge.dismiss();
  assert.equal(bridge.json('state').challenge, null);
  interact(bridge, 'bridge-post');
  assert.equal(bridge.number('answer', 1), 1);
  assert.match(bridge.json('state').notice.text, /4 \+ 4 \+ 4/);
  assert.deepEqual(bridge.json('state').open, ['bridge-gate']);
  waypoint(bridge, 0, -1);
  assert.equal(bridge.json('frame').position[1] < 0, true);
});

test('a save crosses WebAssembly instances and a failed restore preserves the session', async () => {
  const initial = await open();
  assert.equal(initial.number('select', 'turtle'), 1);
  completeBridge(initial);
  waypoint(initial, 0, -5);
  interact(initial, 'north-sign');
  const data = initial.string('save');

  const resumed = await open();
  assert.equal(resumed.number('restore', data), 1);
  assert.equal(resumed.string('error'), '');
  assert.equal(resumed.string('save'), data);
  assert.deepEqual(resumed.json('frame'), initial.json('frame'));
  assert.deepEqual(resumed.json('state').discovered, initial.json('state').discovered);
  assert.equal(resumed.number('restore', data.replace('WILDWOOD 1', 'WILDWOOD 500')), 0);
  assert.match(resumed.string('error'), /unsupported format/);
  assert.equal(resumed.string('save'), data);
  waypoint(resumed, 6, -11);
  interact(resumed, 'water');
  assert.equal(resumed.number('answer', 0), 1);
  waypoint(resumed, 0, -5);
  waypoint(resumed, -8, -8);
  interact(resumed, 'tracks');
  assert.equal(resumed.number('answer', 2), 1);
  assert.equal(resumed.json('state').finished, true);
});

test('UTF-8, quotes and backslashes survive the wire boundary', async () => {
  const title = 'Glade Café “Moss” \\ "Wood"';
  const edited = world.replace('Fernlight Glade', title);
  const bridge = await open(edited, questions);
  assert.equal(bridge.initialized, 1);
  assert.equal(bridge.json('world').name, title);
});
