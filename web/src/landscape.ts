import * as THREE from 'three';
import type { Area, Barrier, World, WorldObject } from './engine';
import { boulder, box, cylinder, seeded, sphere, taper } from './geometry';

export interface Marker {
  root: THREE.Group;
  object: WorldObject;
  beacon: THREE.Group;
  prop: THREE.Group;
  label: HTMLSpanElement;
}

export interface Terrain {
  root: THREE.Group;
  gates: Map<string, THREE.Group>;
  markers: Map<string, Marker>;
  water: THREE.Mesh[];
}

const grass = '#80a67b';
const bark = '#86694b';
const waterColor = '#589da7';
const timber = '#a4774f';

function ground(world: World): THREE.Group {
  const group = new THREE.Group();
  const [left, near, right, far] = world.bounds;
  const midX = (left + right) / 2;
  const midZ = (near + far) / 2;
  const width = right - left;
  const depth = far - near;
  group.add(box('#55785b', [midX, -0.67, midZ], [width + 0.8, 1, depth + 0.8]));
  group.add(box(grass, [midX, -0.18, midZ], [width, 0.36, depth]));
  for (const x of [left, right]) {
    group.add(box('#658c64', [x, 0.04, midZ], [0.18, 0.09, depth]));
  }
  for (const z of [near, far]) {
    group.add(box('#658c64', [midX, 0.04, z], [width, 0.09, 0.18]));
  }
  return group;
}

function waterPatch(area: Area, group: THREE.Group, lines: THREE.Mesh[]): void {
  const [left, near, right, far] = area;
  const width = right - left;
  const depth = far - near;
  const centerX = (left + right) / 2;
  const centerZ = (near + far) / 2;
  group.add(box('#4d786b', [centerX, 0.012, centerZ], [width, 0.04, depth]));
  group.add(box(waterColor, [centerX, 0.037, centerZ], [width - 0.13, 0.045, depth - 0.13]));
  const random = seeded(Math.floor((left + 40) * 46 + near));
  const count = Math.ceil(width * depth * 0.38);
  for (let index = 0; index < count; ++index) {
    const x = centerX + (random() - 0.5) * (width - 0.9);
    const z = centerZ + (random() - 0.5) * (depth - 0.45);
    const ripple = box(index % 3 ? '#7bb8bc' : '#a5cfd0', [x, 0.066, z], [0.28 + random() * 0.37, 0.009, 0.035]);
    ripple.castShadow = false;
    group.add(ripple);
    lines.push(ripple);
  }
}

function bridge(base: THREE.Group, barrier: Barrier): THREE.Group {
  const gate = new THREE.Group();
  const [left, near, right, far] = barrier.area;
  const centerX = (left + right) / 2;
  const centerZ = (near + far) / 2;
  const depth = far - near;
  const width = right - left;
  const rails = [left + 0.2, right - 0.2];
  base.add(box('#745638', [centerX, 0.09, centerZ], [width, 0.19, depth + 0.35]));
  const boardCount = Math.ceil(depth / 0.27);
  for (let index = 0; index < boardCount; ++index) {
    const z = near + depth * (index + 0.5) / boardCount;
    base.add(box(index % 2 === 0 ? '#ba9164' : '#c39b70', [centerX, 0.195, z],
      [width, 0.09, depth / boardCount - 0.022]));
  }
  for (const x of rails) {
    for (const z of [near, far]) {
      base.add(box(timber, [x, 0.52, z], [0.18, 1.0, 0.19]));
    }
    base.add(box(timber, [x, 0.73, centerZ], [0.11, 0.13, depth]));
  }
  gate.add(box('#9b5937', [centerX, 0.74, far - 0.12], [width - 0.45, 0.34, 0.16]));
  gate.add(box('#9b5937', [centerX, 1.1, far - 0.12], [width - 0.45, 0.18, 0.14]));
  gate.add(box('#ffd07a', [centerX, 0.92, far - 0.02], [0.36, 0.4, 0.13]));
  gate.add(sphere('#785632', [centerX, 0.92, far + 0.06], [0.054, 0.06, 0.025]));
  base.add(gate);
  return gate;
}

function barrierShape(barrier: Barrier, root: THREE.Group, water: THREE.Mesh[]): void {
  if (!barrier.id.includes('rock')) {
    waterPatch(barrier.area, root, water);
    return;
  }
  const [left, near, right, far] = barrier.area;
  const random = seeded(901);
  for (let x = left + 0.48; x < right; x += 0.9) {
    for (let z = near + 0.46; z < far; z += 0.9) {
      const height = 0.2 + random() * 0.35;
      const stone = boulder('#7d8984', [x, height * 0.65, z], [0.58, height, 0.55]);
      stone.rotation.y = random() * Math.PI;
      root.add(stone);
    }
  }
}

const samplePalette: Record<string, string> = {
  cedar: '#729c71',
  willow: '#b4c879',
  maple: '#d78953',
};

function bundle(object: WorldObject): THREE.Group {
  const group = new THREE.Group();
  for (let index = 0; index < 3; ++index) {
    const board = box(index === 1 ? '#c89a64' : '#ad7e51', [0, 0.1 + 0.115 * index, 0], [0.81, 0.11, 0.41]);
    board.rotation.y = (index - 1) * 0.16;
    group.add(board);
  }
  group.add(box('#e1c992', [0, 0.232, 0], [0.15, 0.38, 0.43]));
  const leaf = sphere(samplePalette[object.id] ?? '#90ad6b', [0.15, 0.46, 0], [0.29, 0.066, 0.13]);
  leaf.rotation.z = 0.34;
  group.add(leaf);
  return group;
}

function sign(object: WorldObject): THREE.Group {
  const group = new THREE.Group();
  const station = object.kind === 'station';
  group.add(box(bark, [0, 0.53, 0], [0.14, 1.13, 0.14]));
  group.add(box(station ? '#685981' : '#795840', [0, 1.07, 0], [0.89, 0.46, 0.18]));
  group.add(box(station ? '#caaeec' : '#ebc993', [0, 1.07, 0.1], [0.69, 0.27, 0.029]));
  for (const x of [-0.35, 0.35]) {
    group.add(sphere('#eddaae', [x, 1.07, 0.105], [0.032, 0.032, 0.02]));
  }
  if (object.id === 'tracks') {
    for (const side of [-1, 1]) {
      for (let toe = -1; toe <= 1; ++toe) {
        group.add(sphere('#726451', [side * 0.32 + toe * 0.1, 0.018, 0.63 + Math.abs(toe) * 0.08],
          [0.062, 0.015, 0.15]));
      }
    }
  }
  if (object.id === 'water') {
    const drop = sphere('#72c2cc', [0, 1.57, 0], [0.14, 0.23, 0.13]);
    group.add(drop);
  }
  return group;
}

function landmark(object: WorldObject): THREE.Group {
  const group = new THREE.Group();
  group.add(boulder('#777f69', [0, 0.27, 0], [0.64, 0.41, 0.48]));
  group.add(boulder('#a0ad7c', [-0.1, 0.49, 0.09], [0.41, 0.25, 0.35]));
  if (object.id === 'ferns') {
    for (let index = 0; index < 6; ++index) {
      const theta = index * Math.PI / 3;
      const leaf = taper('#4d865d', [Math.cos(theta) * 0.39, 0.4, Math.sin(theta) * 0.39],
        [0.15, 0.65, 0.18]);
      leaf.rotation.set(Math.sin(theta) * 0.66, 0, -Math.cos(theta) * 0.66);
      group.add(leaf);
    }
  }
  return group;
}

function marker(object: WorldObject, labels: HTMLElement): Marker {
  const root = new THREE.Group();
  root.position.set(object.position[0], 0.03, object.position[1]);
  const prop = object.kind === 'sample' ? bundle(object) :
    object.kind === 'landmark' ? landmark(object) : sign(object);
  const beacon = new THREE.Group();
  const color = object.kind === 'sample' ? '#ffe198' : '#d2c9f5';
  const gem = boulder(color, [0, 0, 0], [0.14, 0.21, 0.14]);
  gem.castShadow = false;
  beacon.position.y = object.kind === 'sample' ? 1.04 : 1.69;
  beacon.add(gem);
  const disk = cylinder(object.kind === 'sample' ? '#b2bc7f' : '#aebf9e',
    [0, 0.008, 0], [0.58, 0.032, 0.58]);
  disk.castShadow = false;
  root.add(disk, prop, beacon);

  const label = document.createElement('span');
  label.className = 'world-label';
  label.dataset.kind = object.kind;
  label.textContent = object.name;
  label.hidden = true;
  labels.append(label);
  return { root, object, beacon, prop, label };
}

const paths: readonly (readonly [number, number])[][] = [
  [[0, 14], [0, 9], [0.15, 4], [0, 0], [0, -5], [0, -14]],
  [[0, 8], [-3, 8.2], [-7, 8], [-6, 2]],
  [[0, 7], [3, 6], [6, 5]],
  [[0, -5], [-4, -6.6], [-8, -8]],
  [[0, -5], [4, -7], [6, -11]],
];

function pathStones(world: World, root: THREE.Group): void {
  const random = seeded(177);
  for (const path of paths) {
    for (let index = 1; index < path.length; ++index) {
      const [x, z] = path[index - 1];
      const [endX, endZ] = path[index];
      const length = Math.hypot(endX - x, endZ - z);
      for (let distance = 0; distance < length; distance += 0.83) {
        const px = x + (endX - x) * (distance / length) + (random() - 0.5) * 0.75;
        const pz = z + (endZ - z) * (distance / length) + (random() - 0.5) * 0.75;
        if (world.barriers.some(({ area: [left, near, right, far] }) =>
          px > left - 0.3 && px < right + 0.3 && pz > near - 0.3 && pz < far + 0.3)) {
          continue;
        }
        const stone = boulder('#c1c49a', [px, 0.009, pz], [0.26 + random() * 0.23, 0.034, 0.24]);
        stone.castShadow = false;
        stone.rotation.y = random() * Math.PI;
        root.add(stone);
      }
    }
  }
}

function trees(world: World, root: THREE.Group): void {
  const [left, near, right, far] = world.bounds;
  const random = seeded(583);
  const canopy = ['#3f7460', '#508369', '#578c62', '#67996a'];
  for (let index = 0; index < 54; ++index) {
    const side = index % 4;
    const along = random();
    const offset = 0.37 + random() * 2.25;
    const x = side === 0 ? left + offset : side === 1 ? right - offset : left + along * (right - left);
    const z = side === 2 ? near + offset : side === 3 ? far - offset : near + along * (far - near);
    if (world.barriers.some(({ area: [a, b, c, d] }) => x >= a && x <= c && z >= b && z <= d)) {
      continue;
    }
    if (world.objects.some(({ position }) => Math.hypot(x - position[0], z - position[1]) < 1.6)) {
      continue;
    }
    const height = 1.8 + random() * 2.15;
    const width = 0.57 + random() * 0.65;
    root.add(cylinder(bark, [x, height * 0.36, z], [0.14, height * 0.72, 0.14]));
    for (let tier = 0; tier < 3; ++tier) {
      const radius = width * (1 - tier * 0.2);
      const crown = taper(canopy[(index + tier) % canopy.length],
        [x, height * (0.54 + tier * 0.17), z], [radius, height * 0.54, radius]);
      crown.rotation.y = index;
      root.add(crown);
    }
  }
}

function flowers(world: World, root: THREE.Group): void {
  const [left, near, right, far] = world.bounds;
  const random = seeded(250);
  const tint = ['#f2db8a', '#f1be9e', '#dfd1f0', '#f8edcc'];
  for (let index = 0; index < 106; ++index) {
    const x = left + 1 + random() * (right - left - 2);
    const z = near + 1 + random() * (far - near - 2);
    if (world.barriers.some(({ area: [a, b, c, d] }) => x > a && x < c && z > b && z < d)) {
      continue;
    }
    if (world.objects.some(({ position }) => Math.hypot(x - position[0], z - position[1]) < 0.7)) {
      continue;
    }
    const height = 0.12 + random() * 0.16;
    const stem = taper('#55916b', [x, height / 2, z], [0.059, height, 0.06]);
    const head = sphere(tint[index % tint.length], [x, height, z], [0.085, 0.034, 0.072]);
    stem.castShadow = head.castShadow = false;
    root.add(stem, head);
  }
}

export function makeTerrain(world: World, labels: HTMLElement): Terrain {
  const root = ground(world);
  const water: THREE.Mesh[] = [];
  const gates = new Map<string, THREE.Group>();
  const markers = new Map<string, Marker>();
  for (const barrier of world.barriers) {
    if (barrier.gate) {
      gates.set(barrier.id, bridge(root, barrier));
    } else {
      barrierShape(barrier, root, water);
    }
  }
  pathStones(world, root);
  trees(world, root);
  flowers(world, root);
  for (const object of world.objects) {
    const entry = marker(object, labels);
    markers.set(object.id, entry);
    root.add(entry.root);
  }
  return { root, gates, markers, water };
}
