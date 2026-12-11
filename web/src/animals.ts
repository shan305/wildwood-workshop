import * as THREE from 'three';
import type { Animal } from './engine';
import { box, sphere, taper } from './geometry';

export interface AnimalModel {
  root: THREE.Group;
  body: THREE.Group;
  legs: THREE.Group[];
  tail: THREE.Group;
  gait: number;
  radius: number;
}

const charcoal = '#292825';
const cream = '#fff0cf';

function eyes(head: THREE.Group, x: number, y: number, z: number): void {
  for (const side of [-1, 1]) {
    head.add(sphere(charcoal, [side * x, y, z], [0.066, 0.081, 0.056]));
    head.add(sphere('#ffffff', [side * x - 0.013, y + 0.023, z + 0.043], [0.021, 0.021, 0.016]));
  }
}

function legs(body: THREE.Group, color: string, width: number, height: number, length: number): THREE.Group[] {
  const result: THREE.Group[] = [];
  for (const z of [-length, length]) {
    for (const x of [-width, width]) {
      const leg = new THREE.Group();
      leg.position.set(x, height, z);
      leg.add(sphere(color, [0, -height * 0.49, 0.025], [0.145, height * 0.64, 0.19]));
      body.add(leg);
      result.push(leg);
    }
  }
  return result;
}

function fox(body: THREE.Group, tail: THREE.Group, color: string): THREE.Group[] {
  body.add(sphere(color, [0, 0.51, 0], [0.36, 0.37, 0.54]));
  body.add(sphere(cream, [0, 0.48, 0.29], [0.27, 0.3, 0.29]));
  body.add(sphere(color, [0, 0.89, 0.34], [0.37, 0.33, 0.35]));
  body.add(sphere(cream, [0, 0.76, 0.59], [0.29, 0.17, 0.21]));
  body.add(sphere(charcoal, [0, 0.79, 0.77], [0.086, 0.068, 0.059]));
  for (const side of [-1, 1]) {
    const ear = taper(color, [side * 0.23, 1.25, 0.29], [0.17, 0.42, 0.14]);
    ear.rotation.z = -side * 0.24;
    const inner = taper('#ebae87', [side * 0.23, 1.23, 0.366], [0.102, 0.27, 0.088]);
    inner.rotation.z = ear.rotation.z;
    body.add(ear, inner);
  }
  eyes(body, 0.185, 0.94, 0.615);
  tail.position.set(0, 0.53, -0.38);
  const brush = sphere(color, [0, 0.12, -0.39], [0.24, 0.22, 0.51]);
  brush.rotation.x = 0.31;
  tail.add(brush, sphere(cream, [0, 0.23, -0.73], [0.157, 0.14, 0.21]));
  return legs(body, '#734530', 0.23, 0.35, 0.27);
}

function rabbit(body: THREE.Group, tail: THREE.Group, color: string): THREE.Group[] {
  body.add(sphere(color, [0, 0.5, -0.13], [0.39, 0.43, 0.5]));
  body.add(sphere(cream, [0, 0.52, 0.22], [0.255, 0.31, 0.25]));
  body.add(sphere(color, [0, 0.91, 0.28], [0.35, 0.35, 0.34]));
  for (const side of [-1, 1]) {
    const ear = sphere(color, [side * 0.18, 1.45, 0.22], [0.121, 0.43, 0.131]);
    const inner = sphere('#eca793', [side * 0.18, 1.46, 0.306], [0.074, 0.318, 0.064]);
    ear.rotation.z = inner.rotation.z = -side * 0.19;
    body.add(ear, inner, sphere(cream, [side * 0.101, 0.785, 0.563], [0.14, 0.12, 0.11]));
  }
  body.add(sphere('#855c52', [0, 0.85, 0.625], [0.07, 0.055, 0.047]));
  eyes(body, 0.198, 0.99, 0.55);
  tail.position.set(0, 0.46, -0.57);
  tail.add(sphere(cream, [0, 0.03, -0.07], [0.179, 0.16, 0.17]));
  return legs(body, color, 0.26, 0.27, 0.25);
}

function turtle(body: THREE.Group, tail: THREE.Group, color: string): THREE.Group[] {
  body.add(sphere('#b7a160', [0, 0.29, 0], [0.51, 0.23, 0.61]));
  body.add(sphere('#526744', [0, 0.45, -0.06], [0.51, 0.37, 0.61]));
  body.add(sphere('#85934e', [0, 0.67, -0.1], [0.29, 0.17, 0.33]));
  for (const side of [-1, 1]) {
    for (const z of [-0.32, 0.15]) {
      const patch = box('#b4ad61', [side * 0.3, 0.615, z], [0.17, 0.079, 0.19]);
      patch.rotation.z = -side * 0.48;
      patch.rotation.y = side * 0.25;
      body.add(patch);
    }
  }
  body.add(sphere(color, [0, 0.37, 0.57], [0.265, 0.238, 0.28]));
  body.add(sphere('#bad680', [0, 0.3, 0.708], [0.208, 0.124, 0.146]));
  eyes(body, 0.153, 0.455, 0.747);
  tail.position.set(0, 0.22, -0.48);
  const tip = taper(color, [0, -0.023, -0.18], [0.12, 0.34, 0.12]);
  tip.rotation.x = -Math.PI / 2;
  tail.add(tip);
  return legs(body, color, 0.37, 0.22, 0.32);
}

export function createAnimal(animal: Animal): AnimalModel {
  const root = new THREE.Group();
  const body = new THREE.Group();
  const tail = new THREE.Group();
  const color = '#' + animal.color;
  root.add(body);
  body.add(tail);
  if (animal.id === 'rabbit') {
    return { root, body, tail, legs: rabbit(body, tail, color), gait: 11, radius: 0.14 };
  }
  if (animal.id === 'turtle') {
    return { root, body, tail, legs: turtle(body, tail, color), gait: 8, radius: 0.027 };
  }
  return { root, body, tail, legs: fox(body, tail, color), gait: 12, radius: 0.068 };
}

export function animateAnimal(model: AnimalModel, phase: number, stride: number, idle: number): void {
  model.body.position.y = Math.abs(Math.sin(phase)) * model.radius * stride;
  model.body.rotation.x = Math.cos(phase) * model.radius * stride * 0.32;
  model.tail.rotation.y = Math.sin(phase * 0.7 + idle) * (0.095 + stride * 0.2);
  for (const [index, leg] of model.legs.entries()) {
    const offset = index === 0 || index === 3 ? 0 : Math.PI;
    leg.rotation.x = Math.sin(phase + offset) * 0.52 * stride;
  }
}
