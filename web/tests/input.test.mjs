import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { importSource } from './load-typescript.mjs';

const { Input } = await importSource('input.ts');

class Control extends EventTarget {
  constructor(direction) {
    super();
    this.dataset = { move: direction };
    const classes = new Set();
    this.classList = {
      contains: (name) => classes.has(name),
      add: (name) => { classes.add(name); },
      remove: (name) => { classes.delete(name); },
    };
    this.capture = null;
  }

  setPointerCapture(id) {
    this.capture = id;
  }
}

function event(target, type, properties = {}) {
  const value = Object.assign(new Event(type, { cancelable: true }), properties);
  target.dispatchEvent(value);
  return value;
}

function setup(t) {
  const originalWindow = Object.getOwnPropertyDescriptor(globalThis, 'window');
  const originalDocument = Object.getOwnPropertyDescriptor(globalThis, 'document');
  const hostWindow = new EventTarget();
  const hostDocument = new EventTarget();
  hostDocument.hidden = false;
  const directions = new Map(['up', 'down', 'left', 'right'].map((direction) =>
    [direction, new Control(direction)]));
  hostDocument.querySelectorAll = () => [...directions.values()].filter((element) =>
    element.classList.contains('pressed'));
  Object.defineProperty(globalThis, 'window', { value: hostWindow, configurable: true });
  Object.defineProperty(globalThis, 'document', { value: hostDocument, configurable: true });
  t.after(() => {
    if (originalWindow) {
      Object.defineProperty(globalThis, 'window', originalWindow);
    } else {
      delete globalThis.window;
    }
    if (originalDocument) {
      Object.defineProperty(globalThis, 'document', originalDocument);
    } else {
      delete globalThis.document;
    }
  });

  const actions = { allowed: true, interact: 0, journal: 0 };
  const input = new Input({
    canMove: () => actions.allowed,
    interact: () => { ++actions.interact; },
    journal: () => { ++actions.journal; },
  }, { querySelectorAll: () => directions.values() });

  return {
    input,
    actions,
    window: hostWindow,
    document: hostDocument,
    controls: directions,
    press: (code, modifiers = {}) => event(hostWindow, 'keydown', { code, ...modifiers }),
    release: (code) => event(hostWindow, 'keyup', { code }),
    pointer: (direction, type, pointerId, button = 0) =>
      event(directions.get(direction), type, { pointerId, button }),
  };
}

test('WASD, arrows and diagonal axes share one coordinate convention', (t) => {
  const { input, press, release } = setup(t);
  assert.deepEqual(input.axes(), [0, 0]);
  assert.equal(press('KeyW').defaultPrevented, true);
  assert.deepEqual(input.axes(), [0, -1]);
  press('ArrowRight');
  assert.deepEqual(input.axes(), [1, -1]);
  release('KeyW');
  assert.deepEqual(input.axes(), [1, 0]);
  release('ArrowRight');
  assert.deepEqual(input.axes(), [0, 0]);
  press('KeyS');
  press('KeyA');
  assert.deepEqual(input.axes(), [-1, 1]);
  release('KeyA');
  press('KeyD');
  assert.deepEqual(input.axes(), [1, 1]);
});

test('releasing one alias keeps a second held alias active', (t) => {
  const { input, press, release } = setup(t);
  press('ArrowUp');
  press('KeyW');
  assert.deepEqual(input.axes(), [0, -1]);
  release('ArrowUp');
  assert.deepEqual(input.axes(), [0, -1]);
  release('KeyW');
  assert.deepEqual(input.axes(), [0, 0]);
});

test('opposite directions cancel until a control is released', (t) => {
  const { input, press, release } = setup(t);
  press('ArrowLeft');
  press('ArrowRight');
  press('ArrowDown');
  assert.deepEqual(input.axes(), [0, 1]);
  release('ArrowLeft');
  assert.deepEqual(input.axes(), [1, 1]);
  release('ArrowRight');
  release('ArrowDown');
  assert.deepEqual(input.axes(), [0, 0]);
});

test('interaction and journal shortcuts trigger once on a held key', (t) => {
  const { actions, press, release } = setup(t);
  assert.equal(press('KeyE').defaultPrevented, true);
  press('KeyE', { repeat: true });
  press('KeyE', { repeat: true });
  assert.equal(actions.interact, 1);
  release('KeyE');
  press('KeyE');
  assert.equal(actions.interact, 2);
  assert.equal(press('KeyJ').defaultPrevented, true);
  press('KeyJ', { repeat: true });
  assert.equal(actions.journal, 1);
});

test('modal and camp states leave browser keyboard behavior available', (t) => {
  const { actions, input, press, pointer } = setup(t);
  actions.allowed = false;
  assert.equal(press('ArrowLeft').defaultPrevented, false);
  assert.equal(press('KeyE').defaultPrevented, false);
  assert.equal(press('KeyJ').defaultPrevented, false);
  assert.equal(pointer('up', 'pointerdown', 1).defaultPrevented, false);
  assert.equal(actions.interact, 0);
  assert.equal(actions.journal, 0);
  assert.deepEqual(input.axes(), [0, 0]);
});

test('browser shortcuts with modifiers and Tab keep their normal behavior', (t) => {
  const { actions, input, press } = setup(t);
  for (const modifier of ['metaKey', 'altKey', 'ctrlKey']) {
    assert.equal(press('KeyW', { [modifier]: true }).defaultPrevented, false);
    assert.equal(press('KeyJ', { [modifier]: true }).defaultPrevented, false);
    assert.equal(press('KeyE', { [modifier]: true }).defaultPrevented, false);
  }
  assert.equal(press('Tab').defaultPrevented, false);
  assert.equal(actions.interact, 0);
  assert.equal(actions.journal, 0);
  assert.deepEqual(input.axes(), [0, 0]);
});

test('keyboard movement and multiple captured touch pointers combine', (t) => {
  const { input, controls, press, release, pointer } = setup(t);
  assert.equal(pointer('up', 'pointerdown', 11).defaultPrevented, true);
  assert.equal(controls.get('up').capture, 11);
  assert.equal(controls.get('up').classList.contains('pressed'), true);
  pointer('right', 'pointerdown', 12);
  assert.deepEqual(input.axes(), [1, -1]);
  press('ArrowDown');
  assert.deepEqual(input.axes(), [1, 0]);
  pointer('right', 'pointerup', 12);
  assert.equal(controls.get('right').classList.contains('pressed'), false);
  assert.deepEqual(input.axes(), [0, 0]);
  release('ArrowDown');
  assert.deepEqual(input.axes(), [0, -1]);
  pointer('up', 'lostpointercapture', 11);
  assert.equal(controls.get('up').classList.contains('pressed'), false);
  assert.deepEqual(input.axes(), [0, 0]);
});

test('pointer cancellation releases a direction and ignores right clicks', (t) => {
  const { input, controls, pointer } = setup(t);
  assert.equal(pointer('left', 'pointerdown', 1, 2).defaultPrevented, false);
  assert.equal(controls.get('left').capture, null);
  assert.deepEqual(input.axes(), [0, 0]);
  pointer('left', 'pointerdown', 2);
  assert.deepEqual(input.axes(), [-1, 0]);
  pointer('left', 'pointercancel', 2);
  assert.equal(controls.get('left').classList.contains('pressed'), false);
  assert.deepEqual(input.axes(), [0, 0]);
});

test('blur clears all input and ignores repeats from the old focus', (t) => {
  const { input, controls, window, press, pointer } = setup(t);
  pointer('up', 'pointerdown', 1);
  press('ArrowLeft');
  assert.deepEqual(input.axes(), [-1, -1]);
  event(window, 'blur');
  assert.deepEqual(input.axes(), [0, 0]);
  assert.equal(controls.get('up').classList.contains('pressed'), false);
  press('ArrowLeft', { repeat: true });
  assert.deepEqual(input.axes(), [0, 0]);
});

test('tab visibility automatically clears held input when hidden', (t) => {
  const { input, document, press, pointer } = setup(t);
  press('ArrowLeft');
  pointer('down', 'pointerdown', 1);
  event(document, 'visibilitychange');
  assert.deepEqual(input.axes(), [-1, 1]);
  document.hidden = true;
  event(document, 'visibilitychange');
  assert.deepEqual(input.axes(), [0, 0]);
});

test('opening a dialog can clear controls without waiting for a pointer release', (t) => {
  const { input, actions, controls, press, pointer } = setup(t);
  press('ArrowRight');
  pointer('up', 'pointerdown', 19);
  pointer('left', 'pointerdown', 20);
  actions.allowed = false;
  input.clear();
  assert.deepEqual(input.axes(), [0, 0]);
  assert.equal(controls.get('up').classList.contains('pressed'), false);
  assert.equal(controls.get('left').classList.contains('pressed'), false);
  pointer('up', 'pointerup', 19);
  pointer('left', 'pointerup', 20);
  actions.allowed = true;
  assert.deepEqual(input.axes(), [0, 0]);
});

test('two touches on one direction keep it held until both pointers release', (t) => {
  const { input, controls, pointer } = setup(t);
  pointer('down', 'pointerdown', 1);
  pointer('down', 'pointerdown', 2);
  pointer('down', 'pointerup', 1);
  assert.deepEqual(input.axes(), [0, 1]);
  assert.equal(controls.get('down').classList.contains('pressed'), true);
  pointer('down', 'pointercancel', 2);
  assert.deepEqual(input.axes(), [0, 0]);
  assert.equal(controls.get('down').classList.contains('pressed'), false);
});
