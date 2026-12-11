import * as THREE from 'three';
import { animateAnimal, createAnimal, type AnimalModel } from './animals';
import type { Frame, State, World } from './engine';
import { makeTerrain, type Terrain } from './landscape';

const viewOffset = new THREE.Vector3(0, 15, 15.5);

export class View {
  private readonly scene = new THREE.Scene();
  private readonly camera = new THREE.OrthographicCamera(-12, 12, 10, -10, 0.25, 110);
  private readonly renderer: THREE.WebGLRenderer;
  private readonly terrain: Terrain;
  private readonly models = new Map<string, AnimalModel>();
  private readonly target = new THREE.Vector3();
  private readonly projected = new THREE.Vector3();
  private readonly windowSize = new THREE.Vector2();
  private player: AnimalModel | undefined;
  private phase = 0;
  private elapsed = 0;
  private dirty = true;
  private snap = true;
  private reduceMotion = matchMedia('(prefers-reduced-motion: reduce)');

  constructor(private readonly host: HTMLElement, private readonly world: World) {
    this.renderer = new THREE.WebGLRenderer({
      antialias: true,
      powerPreference: 'low-power',
    });
    this.renderer.setPixelRatio(Math.min(devicePixelRatio, 1.75));
    this.renderer.shadowMap.enabled = true;
    this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
    this.renderer.outputColorSpace = THREE.SRGBColorSpace;
    this.renderer.setClearColor('#bcd1b2');
    this.renderer.domElement.setAttribute('aria-hidden', 'true');
    const labels = document.createElement('div');
    labels.className = 'world-labels';
    labels.setAttribute('aria-hidden', 'true');
    host.append(this.renderer.domElement, labels);
    this.terrain = makeTerrain(world, labels);
    this.scene.add(this.terrain.root);
    this.scene.add(new THREE.HemisphereLight('#fff9de', '#617f70', 2.6));

    const sun = new THREE.DirectionalLight('#ffeac8', 2.7);
    sun.position.set(-13, 24, 10);
    sun.castShadow = true;
    Object.assign(sun.shadow.camera, { left: -25, right: 25, top: 23, bottom: -23, near: 0.25, far: 66 });
    sun.shadow.mapSize.set(1536, 1536);
    sun.shadow.normalBias = 0.065;
    this.scene.add(sun, sun.target);

    for (const animal of world.animals) {
      const model = createAnimal(animal);
      model.root.visible = false;
      this.models.set(animal.id, model);
      this.scene.add(model.root);
    }
    new ResizeObserver(() => {
      this.resize();
    }).observe(host);
    this.resize();
  }

  private resize(): void {
    const width = Math.max(1, this.host.clientWidth);
    const height = Math.max(1, this.host.clientHeight);
    this.windowSize.set(width, height);
    const aspect = width / height;
    const halfHeight = aspect > 1 ? 9.6 : 12.2;
    this.camera.left = -halfHeight * aspect;
    this.camera.right = halfHeight * aspect;
    this.camera.top = halfHeight;
    this.camera.bottom = -halfHeight;
    this.camera.updateProjectionMatrix();
    this.renderer.setSize(width, height);
    this.dirty = true;
  }

  sync(state: State): void {
    const selected = this.models.get(state.animal);
    if (selected !== this.player) {
      if (this.player) {
        this.player.root.visible = false;
      }
      this.player = selected;
      this.snap = true;
    }
    for (const [id, gate] of this.terrain.gates) {
      gate.visible = !state.open.includes(id);
    }
    for (const marker of this.terrain.markers.values()) {
      const { object, prop, beacon } = marker;
      if (object.kind === 'sample') {
        const collected = state.samples.includes(object.id);
        prop.visible = !collected;
        beacon.visible = !collected;
      } else if (object.kind === 'station') {
        const quest = state.quests.find(({ station }) => station === object.id);
        beacon.visible = quest?.stage === 'ready';
      } else {
        beacon.visible = false;
      }
    }
    this.dirty = true;
  }

  render(frame: Frame, moved: boolean, delta: number, playing: boolean): void {
    const [x, z] = playing ? frame.position : this.world.spawn;
    const steady = this.reduceMotion.matches;
    if (this.player) {
      const root = this.player.root;
      root.visible = playing;
      root.position.set(frame.position[0], 0.045, frame.position[1]);
      root.rotation.y = frame.facing;
      this.phase += moved && !steady ? delta * this.player.gait : 0;
      animateAnimal(this.player, this.phase, moved && !steady ? 1 : 0, this.elapsed);
    }

    const goalX = playing ? x : 0;
    const goalZ = playing ? z - 2.5 : 3.5;
    const smoothing = this.snap || steady ? 1 : 1 - Math.exp(-delta * 8);
    const cameraMoves = Math.abs(goalX - this.target.x) + Math.abs(goalZ - this.target.z) > 0.005;
    this.target.x += (goalX - this.target.x) * smoothing;
    this.target.z += (goalZ - this.target.z) * smoothing;
    this.camera.position.copy(this.target).add(viewOffset);
    this.camera.lookAt(this.target);
    this.camera.updateMatrixWorld();
    this.snap = false;

    if (!steady) {
      this.elapsed += delta;
      for (const { beacon, object } of this.terrain.markers.values()) {
        if (beacon.visible) {
          const height = object.kind === 'sample' ? 1.04 : 1.69;
          beacon.position.y = height + 0.14 * Math.sin(this.elapsed * 2.9 + beacon.id);
          beacon.rotation.y = this.elapsed * 0.9;
        }
      }
      for (const [index, line] of this.terrain.water.entries()) {
        line.scale.x = 0.42 + Math.sin(index + this.elapsed * 1.6) * 0.11;
      }
    }
    this.placeLabels(frame, playing);
    if (this.dirty || moved || cameraMoves || !steady) {
      this.renderer.render(this.scene, this.camera);
      this.dirty = false;
    }
  }

  private placeLabels(frame: Frame, playing: boolean): void {
    for (const marker of this.terrain.markers.values()) {
      const { label, object, prop } = marker;
      const [x, z] = object.position;
      const distance = Math.hypot(frame.position[0] - x, frame.position[1] - z);
      const visible = playing && prop.visible && (distance < 6.5 || object.id === frame.nearby);
      if (!visible) {
        label.hidden = true;
        continue;
      }
      const y = object.kind === 'sample' ? 1.54 : object.kind === 'landmark' ? 1.3 : 2.16;
      this.projected.set(x, y, z).project(this.camera);
      label.hidden = Math.abs(this.projected.x) > 0.95 || Math.abs(this.projected.y) > 0.92;
      if (!label.hidden) {
        label.style.left = (this.projected.x * 0.5 + 0.5) * this.windowSize.x + 'px';
        label.style.top = (0.5 - this.projected.y * 0.5) * this.windowSize.y + 'px';
      }
    }
  }
}
