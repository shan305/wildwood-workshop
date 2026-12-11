export const slot = 'wildwood-workshop.manual-save';

export interface StoredSave {
  source: string;
  savedAt: string;
}

export function readSave(storage: Storage): StoredSave | null {
  const raw = storage.getItem(slot);
  if (raw === null) {
    return null;
  }
  if (raw.length > 64 * 1024) {
    throw new Error('This browser save is too large.');
  }
  let value: unknown;
  try {
    value = JSON.parse(raw);
  } catch {
    throw new Error('This browser save could not be read.');
  }
  if (!value || typeof value !== 'object' ||
      !('source' in value) || typeof value.source !== 'string' ||
      !('savedAt' in value) || typeof value.savedAt !== 'string' ||
      !Number.isFinite(Date.parse(value.savedAt))) {
    throw new Error('This browser save has an unrecognized format.');
  }
  return { source: value.source, savedAt: value.savedAt };
}

export function writeSave(storage: Storage, source: string): StoredSave {
  if (!source) {
    throw new Error('Choose an explorer before saving.');
  }
  const entry: StoredSave = { source, savedAt: new Date().toISOString() };
  storage.setItem(slot, JSON.stringify(entry));
  return entry;
}
