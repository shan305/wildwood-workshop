import { strict as assert } from 'node:assert';
import { test } from 'node:test';
import { importSource } from './load-typescript.mjs';

const { readSave, writeSave, slot } = await importSource('storage.ts');

function storageFixture() {
  const values = new Map();
  return {
    getItem: (key) => values.get(key) ?? null,
    setItem: (key, value) => { values.set(key, value); },
    values,
  };
}

function saveFor(animal) {
  return [
    'WILDWOOD 1',
    'world fernlight-1',
    'animal ' + animal,
    'position 0 12 0',
    'samples 0',
    'completed 0',
    'discovered 0',
    '',
  ].join('\n');
}

test('an empty slot is a normal first visit', () => {
  const storage = storageFixture();
  storage.setItem('some-other-game', 'other data');
  assert.equal(readSave(storage), null);
  assert.equal(storage.values.size, 1);
});

test('the string written by the engine is preserved exactly', () => {
  const storage = storageFixture();
  const source = saveFor('rabbit');
  const before = Date.now();
  const entry = writeSave(storage, source);
  assert.equal(entry.source, source);
  assert.ok(Date.parse(entry.savedAt) >= before);
  assert.ok(Date.parse(entry.savedAt) <= Date.now());
  assert.deepEqual(readSave(storage), entry);
  assert.deepEqual(JSON.parse(storage.getItem(slot)), entry);
  assert.equal(storage.values.size, 1);
});

test('saving only replaces the adventure slot', () => {
  const storage = storageFixture();
  storage.setItem('another-key', 'untouched');
  writeSave(storage, saveFor('fox'));
  const latest = writeSave(storage, saveFor('turtle'));
  assert.deepEqual(readSave(storage), latest);
  assert.match(readSave(storage).source, /animal turtle/);
  assert.equal(storage.getItem('another-key'), 'untouched');
  assert.equal(storage.values.size, 2);
});

test('saving before selecting an animal leaves an existing save available', () => {
  const storage = storageFixture();
  const entry = writeSave(storage, saveFor('rabbit'));
  assert.throws(() => writeSave(storage, ''), /Choose an explorer/);
  assert.deepEqual(readSave(storage), entry);
});

test('truncated JSON remains available for diagnosis and explicit replacement', () => {
  const storage = storageFixture();
  storage.setItem(slot, '{"source":"ABC"');
  assert.throws(() => readSave(storage), /could not be read/);
  assert.equal(storage.getItem(slot), '{"source":"ABC"');
  writeSave(storage, saveFor('fox'));
  assert.match(readSave(storage).source, /animal fox/);
});

test('rejects a missing or wrongly typed envelope field', () => {
  const storage = storageFixture();
  const savedAt = '2026-12-11T10:00:00.000Z';
  const source = saveFor('turtle');
  for (const value of [null, '', [], 0, true, {}, { source }, { savedAt },
    { source: 42, savedAt }, { source, savedAt: 0 }, { source, savedAt: 'yesterday' }]) {
    storage.setItem(slot, JSON.stringify(value));
    assert.throws(() => readSave(storage), /unrecognized format/);
  }
});

test('oversized storage is rejected before parsing', () => {
  const storage = storageFixture();
  storage.setItem(slot, 'x'.repeat(64 * 1024 + 1));
  assert.throws(() => readSave(storage), /too large/);
});

test('quota errors leave the prior save available', () => {
  const storage = storageFixture();
  const prior = writeSave(storage, saveFor('fox'));
  storage.setItem = () => { throw new DOMException('Quota reached', 'QuotaExceededError'); };
  assert.throws(() => writeSave(storage, saveFor('rabbit')), { name: 'QuotaExceededError' });
  assert.deepEqual(readSave(storage), prior);
});

test('an unavailable storage provider reports the original error to the interface', () => {
  const storage = storageFixture();
  const error = new DOMException('Storage is blocked', 'SecurityError');
  storage.getItem = () => { throw error; };
  storage.setItem = () => { throw error; };
  assert.throws(() => readSave(storage), (caught) => caught === error);
  assert.throws(() => writeSave(storage, saveFor('fox')), (caught) => caught === error);
});
