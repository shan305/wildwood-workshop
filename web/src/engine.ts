import worldSource from '../../content/glade.world?raw';
import questionSource from '../../content/glade.questions?raw';

export type Point = readonly [number, number];
export type Area = readonly [number, number, number, number];
export type ObjectKind = 'sample' | 'station' | 'sign' | 'landmark';

export interface Animal {
  id: string;
  name: string;
  species: string;
  description: string;
  color: string;
}

export interface WorldObject {
  id: string;
  kind: ObjectKind;
  name: string;
  position: Point;
  text: string;
}

export interface Barrier {
  id: string;
  area: Area;
  gate: boolean;
}

export interface World {
  id: string;
  name: string;
  bounds: Area;
  spawn: Point;
  animals: Animal[];
  objects: WorldObject[];
  barriers: Barrier[];
}

export interface Frame {
  position: Point;
  facing: number;
  nearby: string;
}

export type QuestStage = 'locked' | 'collecting' | 'ready' | 'complete';

export interface Quest {
  id: string;
  name: string;
  stage: QuestStage;
  collected: number;
  needed: number;
  station: string;
  reward: string;
}

export interface Challenge {
  id: string;
  topic: string;
  prompt: string;
  choices: string[];
}

export interface Notice {
  title: string;
  text: string;
}

export interface State {
  animal: string;
  finished: boolean;
  samples: string[];
  discovered: string[];
  open: string[];
  quests: Quest[];
  notice: Notice;
  challenge: Challenge | null;
}

type Value = string | number;

interface Module {
  ccall(name: string, result: 'string' | 'number' | null, types: string[], args: Value[]): unknown;
}

type Factory = (options: { locateFile: (name: string) => string }) => Promise<Module>;

export class Engine {
  readonly world: World;

  private constructor(private readonly module: Module) {
    this.reset();
    this.world = this.json<World>('world');
  }

  static async start(): Promise<Engine> {
    const base = new URL(import.meta.env.BASE_URL, location.href);
    const directory = new URL('engine/', base);
    const entry = new URL('workshop.mjs', directory);
    const { default: createModule } = (await import(/* @vite-ignore */ entry.href)) as {
      default: Factory;
    };
    return new Engine(await createModule({
      locateFile: (name) => new URL(name, directory).href,
    }));
  }

  reset(): void {
    if (!this.result('init', worldSource, questionSource)) {
      throw new Error(this.string('error'));
    }
  }

  frame(): Frame {
    return this.json<Frame>('frame');
  }

  state(): State {
    return this.json<State>('state');
  }

  select(id: string): boolean {
    return this.result('select', id);
  }

  move(x: number, z: number, seconds: number): boolean {
    return this.result('move', x, z, seconds);
  }

  interact(): boolean {
    return this.result('interact');
  }

  answer(index: number): boolean {
    return this.result('answer', index);
  }

  dismiss(): void {
    this.call('dismiss', null, []);
  }

  save(): string {
    return this.string('save');
  }

  restore(source: string): void {
    if (source.includes('\u0000') || !this.result('restore', source)) {
      throw new Error(source.includes('\u0000') ? 'The save has invalid characters.' : this.string('error'));
    }
  }

  private call(name: string, result: 'string' | 'number' | null, args: Value[]): unknown {
    return this.module.ccall('ww_' + name, result, args.map((value) => typeof value), args);
  }

  private string(name: string): string {
    return this.call(name, 'string', []) as string;
  }

  private result(name: string, ...args: Value[]): boolean {
    return this.call(name, 'number', args) === 1;
  }

  private json<T>(name: string): T {
    return JSON.parse(this.string(name)) as T;
  }
}
