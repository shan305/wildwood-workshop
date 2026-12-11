import * as THREE from 'three';

const cube = new THREE.BoxGeometry(1, 1, 1);
const ball = new THREE.SphereGeometry(1, 12, 8);
const rock = new THREE.DodecahedronGeometry(1);
const cone = new THREE.ConeGeometry(1, 1, 7);
const column = new THREE.CylinderGeometry(1, 1, 1, 10);
const surfaces = new Map<THREE.ColorRepresentation, THREE.MeshStandardMaterial>();

type Color = THREE.ColorRepresentation;
type Triple = readonly [number, number, number];

export function material(color: Color): THREE.MeshStandardMaterial {
  let surface = surfaces.get(color);
  if (!surface) {
    surface = new THREE.MeshStandardMaterial({ color, flatShading: true });
    surfaces.set(color, surface);
  }
  return surface;
}

function solid(
  geometry: THREE.BufferGeometry,
  color: Color,
  position: Triple,
  scale: Triple,
): THREE.Mesh {
  const mesh = new THREE.Mesh(geometry, material(color));
  mesh.position.set(...position);
  mesh.scale.set(...scale);
  mesh.castShadow = true;
  mesh.receiveShadow = true;
  return mesh;
}

export function box(color: Color, position: Triple, scale: Triple): THREE.Mesh {
  return solid(cube, color, position, scale);
}

export function sphere(color: Color, position: Triple, scale: Triple): THREE.Mesh {
  return solid(ball, color, position, scale);
}

export function boulder(color: Color, position: Triple, scale: Triple): THREE.Mesh {
  return solid(rock, color, position, scale);
}

export function taper(color: Color, position: Triple, scale: Triple): THREE.Mesh {
  return solid(cone, color, position, scale);
}

export function cylinder(color: Color, position: Triple, scale: Triple): THREE.Mesh {
  return solid(column, color, position, scale);
}

export function seeded(seed: number): () => number {
  return () => {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
    return seed / 4294967296;
  };
}
