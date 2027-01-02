import type { LiveFrame } from '../api/types';

// Frame storage kept outside React state: frames arrive 25-50 times per second
// and the charts read them directly in their animation loop.

const HISTORY_MAX = 50 * 60 * 5;

class FrameBuffer {
  history: LiveFrame[] = [];
  recorded: LiveFrame[] = [];
  // Bumped on every change so canvases know when to redraw.
  version = 0;

  pushHistory(frame: LiveFrame): void {
    this.history.push(frame);
    if (this.history.length > HISTORY_MAX + 1000) {
      this.history.splice(0, this.history.length - HISTORY_MAX);
    }
    this.version++;
  }

  resetHistory(frames: LiveFrame[] = []): void {
    this.history = frames.slice(-HISTORY_MAX);
    this.version++;
  }
}

export const frameBuffer = new FrameBuffer();

export function framesToCsv(frames: LiveFrame[], channelIds: string[]): string {
  const lines: string[] = [];
  lines.push(['t_ms', ...channelIds].join(';'));
  for (const f of frames) {
    const cells: string[] = [];
    cells.push(f.t.toFixed(0));
    for (const id of channelIds) {
      const v = f.values[id];
      cells.push(v === undefined ? '' : String(Math.round(v * 1000) / 1000));
    }
    lines.push(cells.join(';'));
  }
  return lines.join('\n');
}

// Accepts ';' or ',' separated files with a header row whose first column is time in ms.
export function csvToFrames(text: string): LiveFrame[] {
  const lines = text.split(/\r?\n/).filter((l) => l.trim().length > 0);
  if (lines.length < 2) {
    return [];
  }
  const sep = lines[0].includes(';') ? ';' : ',';
  const header = lines[0].split(sep).map((h) => h.trim());
  const frames: LiveFrame[] = [];
  for (let i = 1; i < lines.length; i++) {
    const cells = lines[i].split(sep);
    const t = Number(cells[0]);
    if (!Number.isFinite(t)) {
      continue;
    }
    const values: Record<string, number> = {};
    for (let j = 1; j < header.length; j++) {
      const v = Number(cells[j]);
      if (cells[j] !== undefined && cells[j] !== '' && Number.isFinite(v)) {
        values[header[j]] = v;
      }
    }
    frames.push({ t, values });
  }
  return frames;
}
