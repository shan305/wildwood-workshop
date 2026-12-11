import './style.css';
import { button, byId, closeDialog, node } from './dom';
import { Engine, type Animal, type Frame, type Notice, type State } from './engine';
import { Input } from './input';
import { fillJournal, updateObjective } from './journal';
import { readSave, writeSave, type StoredSave } from './storage';
import { View } from './view';

const camp = byId('camp');
const campMessage = byId('camp-message');
const animals = byId('animals');
const actionBar = byId('actions');
const resume = byId<HTMLButtonElement>('resume');
const continuation = byId<HTMLButtonElement>('continue');
const saveButton = byId<HTMLButtonElement>('save-button');
const journalButton = byId<HTMLButtonElement>('journal-button');
const campButton = byId<HTMLButtonElement>('camp-button');
const interactButton = byId<HTMLButtonElement>('interact');
const toast = byId('toast');
const objective = byId('objective');
const controls = byId('controls');
const touch = byId('touch');
const quiz = byId<HTMLDialogElement>('quiz');
const choices = byId('choices');
const journal = byId<HTMLDialogElement>('journal');
const replace = byId<HTMLDialogElement>('replace');

function reason(error: unknown): string {
  return error instanceof Error ? error.message : String(error);
}

class Adventure {
  private state: State;
  private frame: Frame;
  private readonly view: View;
  private readonly input: Input;
  private playing = false;
  private lastTime: number | undefined;
  private lastNearby = '';
  private stored: StoredSave | null = null;
  private savedSource = '';
  private pending: (() => void) | undefined;

  constructor(private readonly engine: Engine) {
    this.state = engine.state();
    this.frame = engine.frame();
    this.view = new View(byId('scene'), engine.world);
    this.input = new Input({
      canMove: () => this.playing && !quiz.open && !journal.open && !replace.open,
      interact: () => this.interact(),
      journal: () => this.openJournal(),
    }, touch);
    this.connect();
    this.drawCamp();
    this.refresh();
    requestAnimationFrame(this.tick);
  }

  private connect(): void {
    interactButton.addEventListener('click', () => { this.interact(); });
    journalButton.addEventListener('click', () => { this.openJournal(); });
    saveButton.addEventListener('click', () => { this.save(); });
    campButton.addEventListener('click', () => { this.enterCamp(); });
    resume.addEventListener('click', () => { this.enterGlade(); });
    continuation.addEventListener('click', () => { this.chooseSaved(); });
    byId('toast-close').addEventListener('click', () => {
      this.engine.dismiss();
      toast.hidden = true;
    });
    byId('quiz-close').addEventListener('click', () => { closeDialog(quiz); });
    quiz.addEventListener('close', () => {
      if (this.engine.state().challenge) {
        this.engine.dismiss();
        this.refresh();
      }
      this.input.clear();
    });
    byId('journal-close').addEventListener('click', () => { closeDialog(journal); });
    byId('replace-cancel').addEventListener('click', () => { closeDialog(replace); });
    byId('replace-confirm').addEventListener('click', () => {
      const action = this.pending;
      closeDialog(replace);
      action?.();
    });
    replace.addEventListener('close', () => { this.pending = undefined; });
  }

  private drawCamp(): void {
    let message = this.state.animal ? 'Return to the trail or choose an explorer for a new adventure.' :
      'Choose an explorer and help repair the glade’s footbridge.';
    try {
      this.stored = readSave(localStorage);
    } catch (error) {
      message += ' ' + reason(error);
      this.stored = null;
    }
    resume.hidden = !this.state.animal;
    continuation.hidden = !this.stored;
    campMessage.textContent = message;
    animals.replaceChildren(...this.engine.world.animals.map((animal) => {
      const card = button('', 'animal-card', () => { this.chooseAnimal(animal); });
      card.style.setProperty('--animal-color', '#' + animal.color);
      card.append(
        node('span', 'animal-symbol', { fox: '🦊', rabbit: '🐇', turtle: '🐢' }[animal.id] ?? '🐾'),
        node('strong', undefined, animal.name),
        node('span', 'species', animal.species),
        node('span', 'animal-description', animal.description),
      );
      return card;
    }));
  }

  private chooseAnimal(animal: Animal): void {
    this.confirmReplace('Start a new adventure?', 'Start new adventure',
      () => { this.startAnimal(animal); });
  }

  private chooseSaved(): void {
    this.confirmReplace('Load your saved adventure?', 'Load saved adventure', () => { this.load(); });
  }

  private confirmReplace(title: string, confirm: string, action: () => void): void {
    if (!this.state.animal || this.engine.save() === this.savedSource) {
      action();
      return;
    }
    this.pending = action;
    byId('replace-title').textContent = title;
    byId('replace-message').textContent = 'Your current adventure has unsaved progress.';
    byId('replace-confirm').textContent = confirm;
    replace.showModal();
  }

  private startAnimal(animal: Animal): void {
    if (!this.state.animal) {
      if (this.engine.select(animal.id)) {
        this.enterGlade();
      }
      return;
    }
    const cards = animals.querySelectorAll('button');
    cards.forEach((card) => { card.disabled = true; });
    resume.disabled = continuation.disabled = true;
    try {
      this.engine.reset();
      this.engine.select(animal.id);
      this.savedSource = '';
      this.enterGlade();
    } catch (error) {
      campMessage.textContent = reason(error);
    } finally {
      cards.forEach((card) => { card.disabled = false; });
      resume.disabled = continuation.disabled = false;
    }
  }

  private enterCamp(): void {
    this.playing = false;
    this.input.clear();
    this.engine.dismiss();
    this.refresh();
    this.drawCamp();
    camp.hidden = false;
    actionBar.hidden = objective.hidden = controls.hidden = touch.hidden = true;
    interactButton.hidden = true;
    resume.focus();
  }

  private enterGlade(): void {
    this.playing = true;
    camp.hidden = true;
    actionBar.hidden = objective.hidden = controls.hidden = touch.hidden = false;
    this.refresh();
    this.showNotice({ title: this.engine.world.name, text: 'Follow the markers to find bundles and learning stations.' });
    journalButton.focus();
  }

  private save(): void {
    try {
      const source = this.engine.save();
      this.stored = writeSave(localStorage, source);
      this.savedSource = source;
      this.showNotice({ title: 'Adventure saved', text: 'Continue from camp or after reopening this page.' });
    } catch (error) {
      this.showNotice({ title: 'Could not save', text: reason(error) });
    }
  }

  private load(): void {
    try {
      this.stored = readSave(localStorage);
      if (!this.stored) {
        throw new Error('There is no saved adventure in this browser.');
      }
      this.engine.restore(this.stored.source);
      this.savedSource = this.stored.source;
      this.enterGlade();
      this.showNotice({ title: 'Welcome back', text: 'Your saved adventure is ready.' });
    } catch (error) {
      campMessage.textContent = reason(error);
    }
  }

  private openJournal(): void {
    if (!this.playing || journal.open || quiz.open) {
      return;
    }
    this.input.clear();
    fillJournal(byId('journal-content'), this.engine.world, this.state, this.frame);
    journal.showModal();
  }

  private interact(): void {
    if (!this.playing || journal.open || quiz.open || !this.engine.interact()) {
      return;
    }
    this.refresh();
    if (this.state.challenge) {
      this.input.clear();
      const { prompt, topic, choices: options } = this.state.challenge;
      byId('quiz-topic').textContent = topic;
      byId('quiz-prompt').textContent = prompt;
      byId('quiz-clue').textContent = '';
      choices.replaceChildren(...options.map((text, index) =>
        button(text, 'choice', () => { this.answer(index); })));
      quiz.showModal();
    } else {
      this.showNotice(this.state.notice);
    }
  }

  private answer(index: number): void {
    const completed = this.engine.answer(index);
    this.refresh();
    if (!completed) {
      byId('quiz-clue').textContent = this.state.notice.text;
      return;
    }
    closeDialog(quiz);
    this.showNotice(this.state.notice);
  }

  private showNotice(notice: Notice): void {
    byId('toast-title').textContent = notice.title;
    byId('toast-text').textContent = notice.text;
    toast.hidden = !notice.title;
  }

  private refresh(): void {
    this.state = this.engine.state();
    this.frame = this.engine.frame();
    this.view.sync(this.state);
    this.lastNearby = '';
    this.refreshNearby();
    updateObjective(objective, this.state, this.engine.world);
    if (!this.state.notice.title) {
      toast.hidden = true;
    }
  }

  private refreshNearby(): void {
    if (!this.playing || !this.frame.nearby) {
      interactButton.hidden = true;
      this.lastNearby = '';
      return;
    }
    if (this.frame.nearby !== this.lastNearby) {
      const object = this.engine.world.objects.find(({ id }) => id === this.frame.nearby);
      if (object) {
        interactButton.textContent = 'Interact · ' + object.name;
        interactButton.hidden = false;
      }
      this.lastNearby = this.frame.nearby;
    }
  }

  private tick = (now: number): void => {
    const delta = this.lastTime === undefined ? 0 : Math.min((now - this.lastTime) / 1000, 0.1);
    this.lastTime = now;
    const [x, z] = this.input.axes();
    let moved = false;
    if (this.playing && !quiz.open && !journal.open && (x || z)) {
      moved = this.engine.move(x, z, delta);
      this.frame = this.engine.frame();
      this.refreshNearby();
    }
    this.view.render(this.frame, moved, delta, this.playing);
    requestAnimationFrame(this.tick);
  };
}

void Engine.start().then((engine) => {
  new Adventure(engine);
}).catch((error: unknown) => {
  campMessage.textContent = 'The glade could not start. ' + reason(error);
  console.error(error);
});
