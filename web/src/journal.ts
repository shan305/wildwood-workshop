import { node } from './dom';
import type { Area, Frame, Quest, State, World } from './engine';

function stageDescription(quest: Quest): string {
  switch (quest.stage) {
    case 'collecting': return quest.collected + ' of ' + quest.needed + ' bundles';
    case 'locked': return 'Across the bridge';
    case 'ready': return 'Ready at the station';
    case 'complete': return 'Complete';
  }
}

function mapPosition(element: HTMLElement, bounds: Area, x: number, z: number): void {
  const [left, near, right, far] = bounds;
  element.style.left = 100 * (x - left) / (right - left) + '%';
  element.style.top = 100 * (z - near) / (far - near) + '%';
}

function buildMap(world: World, state: State, frame: Frame): HTMLElement {
  const section = node('section', 'map-section');
  section.append(node('h3', undefined, 'Glade map'));
  const map = node('div', 'map');
  map.setAttribute('aria-hidden', 'true');
  const [left, near, right, far] = world.bounds;
  for (const barrier of world.barriers) {
    const [x, z, endX, endZ] = barrier.area;
    const block = node('span', 'map-barrier');
    block.classList.toggle('map-gate', barrier.gate);
    block.classList.toggle('map-open', state.open.includes(barrier.id));
    mapPosition(block, world.bounds, x, z);
    block.style.width = 100 * (endX - x) / (right - left) + '%';
    block.style.height = 100 * (endZ - z) / (far - near) + '%';
    map.append(block);
  }
  for (const object of world.objects) {
    if (object.kind !== 'station' && object.kind !== 'sample') {
      continue;
    }
    const dot = node('span', 'map-dot');
    dot.dataset.kind = object.kind;
    dot.classList.toggle('map-found', state.samples.includes(object.id));
    dot.title = object.name;
    mapPosition(dot, world.bounds, ...object.position);
    map.append(dot);
  }
  const you = node('span', 'map-you');
  mapPosition(you, world.bounds, ...frame.position);
  map.append(you, node('span', 'map-north', 'N ↑'));
  const key = node('ul', 'map-key');
  for (const [kind, label] of [['you', 'You'], ['sample', 'Bundle'], ['station', 'Station']]) {
    const entry = node('li', undefined, label);
    entry.dataset.kind = kind;
    key.append(entry);
  }

  const nearest = [...world.objects].sort((a, b) =>
    Math.hypot(a.position[0] - frame.position[0], a.position[1] - frame.position[1]) -
    Math.hypot(b.position[0] - frame.position[0], b.position[1] - frame.position[1]))[0];
  const bank = frame.position[1] > 0 ? 'South bank' :
    frame.position[1] < -2 ? 'North bank' : 'At the crossing';
  section.append(map, key, node('p', 'map-position',
    nearest ? bank + ' · Near ' + nearest.name : bank));
  return section;
}

function questList(state: State): HTMLElement {
  const section = node('section', 'journal-quests');
  section.append(node('h3', undefined, 'Quests'));
  const list = node('ul', 'record-list');
  for (const quest of state.quests) {
    const item = node('li');
    const heading = node('strong', undefined, quest.name);
    const stage = node('span', 'quest-stage', stageDescription(quest));
    stage.dataset.stage = quest.stage;
    item.append(heading, stage);
    if (quest.stage === 'complete') {
      item.append(node('p', undefined, quest.reward));
    }
    list.append(item);
  }
  section.append(list);
  return section;
}

function discoveries(world: World, state: State): HTMLElement {
  const section = node('section', 'discoveries');
  section.append(node('h3', undefined, 'Discoveries'));
  const list = node('ul', 'record-list');
  for (const object of world.objects) {
    if (state.discovered.includes(object.id)) {
      const item = node('li');
      item.append(node('strong', undefined, object.name), node('p', undefined, object.text));
      list.append(item);
    }
  }
  if (list.childElementCount) {
    section.append(list);
  } else {
    section.append(node('p', undefined, 'Visit a trail marker to start your collection.'));
  }
  return section;
}

export function fillJournal(host: HTMLElement, world: World, state: State, frame: Frame): void {
  const overview = node('div', 'journal-overview');
  overview.append(questList(state), buildMap(world, state, frame));
  host.replaceChildren(overview, discoveries(world, state));
}

export function updateObjective(host: HTMLElement, state: State, world: World): void {
  const done = state.quests.filter((quest) => quest.stage === 'complete').length;
  const quest = state.quests.find((candidate) => candidate.stage === 'collecting' || candidate.stage === 'ready');
  const station = world.objects.find(({ id }) => quest?.station === id);
  const title = state.finished ? 'Glade explored!' : quest?.name;
  let instruction = 'Open the journal to see your discoveries.';
  if (quest?.stage === 'collecting') {
    instruction = 'Find the board bundles · ' + quest.collected + ' of ' + quest.needed;
  } else if (station) {
    instruction = 'Visit ' + station.name + '.';
  }
  host.replaceChildren(
    node('small', undefined, done + ' / ' + state.quests.length + ' quests'),
    node('strong', undefined, title),
    node('span', undefined, instruction),
  );
}
