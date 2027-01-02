import type { MapInfo } from '../api/types';
import { toPhys, toRaw } from './convert';
import type { Selection } from './selection';

// Every edit is expressed as an operation applied to the selected cells.
// Operations work on physical values, the result is converted back to raw
// (rounded and clamped), so the user always thinks in real units.
export type MapOp =
  | { kind: 'add'; value: number }
  | { kind: 'sub'; value: number }
  | { kind: 'pct'; value: number }
  | { kind: 'mul'; value: number }
  | { kind: 'set'; value: number }
  | { kind: 'smooth'; strength: number; passes: number }
  | { kind: 'interpH' }
  | { kind: 'interpV' }
  | { kind: 'interpBi' }
  | { kind: 'restore'; original: number[][] }
  | { kind: 'paste'; r0: number; c0: number; values: number[][] };

export interface OpContext {
  info: MapInfo;
  xValues: number[];
  yValues: number[];
}

export function applyMapOp(
  ctx: OpContext,
  raw: number[][],
  sel: Selection,
  op: MapOp,
): number[][] {
  const { info } = ctx;
  const phys = raw.map((row) => row.map((v) => toPhys(info, v)));
  let next: number[][];

  switch (op.kind) {
    case 'add':
      next = mapSelected(phys, sel, (v) => v + op.value);
      break;
    case 'sub':
      next = mapSelected(phys, sel, (v) => v - op.value);
      break;
    case 'pct':
      next = mapSelected(phys, sel, (v) => v * (1 + op.value / 100));
      break;
    case 'mul':
      next = mapSelected(phys, sel, (v) => v * op.value);
      break;
    case 'set':
      next = mapSelected(phys, sel, () => op.value);
      break;
    case 'smooth':
      next = smooth(phys, sel, op.strength, op.passes);
      break;
    case 'interpH':
      next = interpolateRuns(phys, sel, ctx.xValues, 'h');
      break;
    case 'interpV':
      next = interpolateRuns(phys, sel, ctx.yValues, 'v');
      break;
    case 'interpBi':
      next = interpolateBilinear(phys, sel, ctx.xValues, ctx.yValues);
      break;
    case 'restore': {
      // Restore works directly on raw values, no conversion needed.
      const out = raw.map((row) => row.slice());
      for (let r = 0; r < out.length; r++) {
        for (let c = 0; c < out[r].length; c++) {
          if (sel[r][c]) {
            out[r][c] = op.original[r][c];
          }
        }
      }
      return out;
    }
    case 'paste':
      next = phys.map((row) => row.slice());
      for (let i = 0; i < op.values.length; i++) {
        for (let j = 0; j < op.values[i].length; j++) {
          const r = op.r0 + i;
          const c = op.c0 + j;
          if (r < next.length && c < next[0].length && Number.isFinite(op.values[i][j])) {
            next[r][c] = op.values[i][j];
          }
        }
      }
      break;
  }

  // Only cells that actually changed are re-quantized, so an operation never
  // drifts untouched cells because of rounding.
  return raw.map((row, r) =>
    row.map((v, c) => {
      if (next[r][c] === phys[r][c]) {
        return v;
      }
      return toRaw(info, next[r][c]);
    }),
  );
}

function mapSelected(
  phys: number[][],
  sel: Selection,
  fn: (v: number) => number,
): number[][] {
  return phys.map((row, r) => row.map((v, c) => (sel[r][c] ? fn(v) : v)));
}

// Weighted 3x3 average (1-2-1 kernel in both directions, i.e. a small Gaussian).
// Only selected cells move; unselected neighbours are used as anchors.
// strength 0..1 blends between the current value and the local average.
function smooth(
  phys: number[][],
  sel: Selection,
  strength: number,
  passes: number,
): number[][] {
  const rows = phys.length;
  const cols = phys[0].length;
  const kernel = [1, 2, 1];
  let cur = phys.map((row) => row.slice());

  for (let p = 0; p < passes; p++) {
    const next = cur.map((row) => row.slice());
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < cols; c++) {
        if (!sel[r][c]) {
          continue;
        }
        let sum = 0;
        let wsum = 0;
        for (let dr = -1; dr <= 1; dr++) {
          for (let dc = -1; dc <= 1; dc++) {
            const rr = r + dr;
            const cc = c + dc;
            if (rr < 0 || rr >= rows || cc < 0 || cc >= cols) {
              continue;
            }
            const w = kernel[dr + 1] * kernel[dc + 1];
            sum += cur[rr][cc] * w;
            wsum += w;
          }
        }
        const avg = sum / wsum;
        next[r][c] = cur[r][c] + (avg - cur[r][c]) * strength;
      }
    }
    cur = next;
  }
  return cur;
}

// For every row (h) or column (v), each contiguous run of selected cells is
// replaced by a straight line between the first and last cell of the run.
// The line follows the axis values, so non-uniform breakpoints are respected.
function interpolateRuns(
  phys: number[][],
  sel: Selection,
  axis: number[],
  dir: 'h' | 'v',
): number[][] {
  const out = phys.map((row) => row.slice());
  const rows = phys.length;
  const cols = phys[0].length;
  const outer = dir === 'h' ? rows : cols;
  const inner = dir === 'h' ? cols : rows;

  const get = (o: number, i: number) => (dir === 'h' ? phys[o][i] : phys[i][o]);
  const isSel = (o: number, i: number) => (dir === 'h' ? sel[o][i] : sel[i][o]);
  const put = (o: number, i: number, v: number) => {
    if (dir === 'h') {
      out[o][i] = v;
    } else {
      out[i][o] = v;
    }
  };

  for (let o = 0; o < outer; o++) {
    let i = 0;
    while (i < inner) {
      if (!isSel(o, i)) {
        i++;
        continue;
      }
      const start = i;
      while (i + 1 < inner && isSel(o, i + 1)) {
        i++;
      }
      const end = i;
      if (end - start >= 2) {
        const a = get(o, start);
        const b = get(o, end);
        for (let k = start + 1; k < end; k++) {
          const t = axisRatio(axis, start, end, k);
          put(o, k, a + (b - a) * t);
        }
      }
      i++;
    }
  }
  return out;
}

// Uses the four corners of the selection bounding box and fills every
// selected cell inside it with the bilinear blend of those corners.
function interpolateBilinear(
  phys: number[][],
  sel: Selection,
  xs: number[],
  ys: number[],
): number[][] {
  let r0 = Infinity;
  let c0 = Infinity;
  let r1 = -1;
  let c1 = -1;
  for (let r = 0; r < sel.length; r++) {
    for (let c = 0; c < sel[r].length; c++) {
      if (sel[r][c]) {
        r0 = Math.min(r0, r);
        c0 = Math.min(c0, c);
        r1 = Math.max(r1, r);
        c1 = Math.max(c1, c);
      }
    }
  }
  const out = phys.map((row) => row.slice());
  if (r1 < 0 || r1 - r0 < 1 || c1 - c0 < 1) {
    return out;
  }
  const q00 = phys[r0][c0];
  const q01 = phys[r0][c1];
  const q10 = phys[r1][c0];
  const q11 = phys[r1][c1];

  for (let r = r0; r <= r1; r++) {
    for (let c = c0; c <= c1; c++) {
      if (!sel[r][c]) {
        continue;
      }
      const u = axisRatio(xs, c0, c1, c);
      const v = axisRatio(ys, r0, r1, r);
      out[r][c] =
        q00 * (1 - u) * (1 - v) +
        q01 * u * (1 - v) +
        q10 * (1 - u) * v +
        q11 * u * v;
    }
  }
  return out;
}

// Position of index k between i0 and i1, following the axis values when they
// are usable and falling back to plain index spacing otherwise.
function axisRatio(axis: number[], i0: number, i1: number, k: number): number {
  if (axis[i1] !== axis[i0]) {
    return (axis[k] - axis[i0]) / (axis[i1] - axis[i0]);
  }
  return (k - i0) / (i1 - i0);
}
