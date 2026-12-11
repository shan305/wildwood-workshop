import type { Point } from './engine';

type Direction = 'up' | 'down' | 'left' | 'right';

const movement: Partial<Record<string, Direction>> = {
  ArrowUp: 'up',
  ArrowDown: 'down',
  ArrowLeft: 'left',
  ArrowRight: 'right',
  KeyW: 'up',
  KeyS: 'down',
  KeyA: 'left',
  KeyD: 'right',
};

interface InputActions {
  canMove: () => boolean;
  interact: () => void;
  journal: () => void;
}

export class Input {
  private readonly keys = new Map<string, Direction>();
  private readonly pointers = new Map<number, Direction>();

  constructor(private readonly actions: InputActions, controls: HTMLElement) {
    window.addEventListener('keydown', this.keyDown);
    window.addEventListener('keyup', (event) => { this.keys.delete(event.code); });
    window.addEventListener('blur', () => { this.clear(); });
    document.addEventListener('visibilitychange', () => {
      if (document.hidden) {
        this.clear();
      }
    });
    for (const button of controls.querySelectorAll<HTMLButtonElement>('button[data-move]')) {
      const direction = button.dataset.move as Direction;
      button.addEventListener('pointerdown', (event) => {
        if (event.button !== 0 || !this.actions.canMove()) {
          return;
        }
        event.preventDefault();
        button.setPointerCapture(event.pointerId);
        this.pointers.set(event.pointerId, direction);
        button.classList.add('pressed');
      });
      const end = (event: PointerEvent) => {
        this.pointers.delete(event.pointerId);
        if (![...this.pointers.values()].includes(direction)) {
          button.classList.remove('pressed');
        }
      };
      button.addEventListener('pointerup', end);
      button.addEventListener('pointercancel', end);
      button.addEventListener('lostpointercapture', end);
    }
  }

  clear(): void {
    this.keys.clear();
    this.pointers.clear();
    for (const button of document.querySelectorAll('.touch .pressed')) {
      button.classList.remove('pressed');
    }
  }

  axes(): Point {
    const active = new Set([...this.keys.values(), ...this.pointers.values()]);
    return [
      Number(active.has('right')) - Number(active.has('left')),
      Number(active.has('down')) - Number(active.has('up')),
    ];
  }

  private keyDown = (event: KeyboardEvent): void => {
    if (event.altKey || event.ctrlKey || event.metaKey || !this.actions.canMove()) {
      return;
    }
    const direction = movement[event.code];
    if (direction) {
      event.preventDefault();
      if (!event.repeat) {
        this.keys.set(event.code, direction);
      }
    } else if (!event.repeat && event.code === 'KeyE') {
      event.preventDefault();
      this.actions.interact();
    } else if (!event.repeat && event.code === 'KeyJ') {
      event.preventDefault();
      this.actions.journal();
    }
  };
}
