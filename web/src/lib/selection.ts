// Selection is a boolean mask with the same shape as the map (rows x cols).
export type Selection = boolean[][];

export interface Cell {
  r: number;
  c: number;
}

export interface Rect {
  r0: number;
  c0: number;
  r1: number;
  c1: number;
}

export function emptySelection(rows: number, cols: number): Selection {
  return Array.from({ length: rows }, () => new Array<boolean>(cols).fill(false));
}

export function fullSelection(rows: number, cols: number): Selection {
  return Array.from({ length: rows }, () => new Array<boolean>(cols).fill(true));
}

export function normRect(a: Cell, b: Cell): Rect {
  return {
    r0: Math.min(a.r, b.r),
    c0: Math.min(a.c, b.c),
    r1: Math.max(a.r, b.r),
    c1: Math.max(a.c, b.c),
  };
}

// Returns a copy of base with the rectangle set to value.
export function withRect(base: Selection, rect: Rect, value: boolean): Selection {
  const out = base.map((row) => row.slice());
  for (let r = rect.r0; r <= rect.r1; r++) {
    for (let c = rect.c0; c <= rect.c1; c++) {
      out[r][c] = value;
    }
  }
  return out;
}

export function countSelected(sel: Selection): number {
  let n = 0;
  for (const row of sel) {
    for (const v of row) {
      if (v) {
        n++;
      }
    }
  }
  return n;
}

// Bounding box of the selected cells, or null when nothing is selected.
export function selectionBounds(sel: Selection): Rect | null {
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
  if (r1 < 0) {
    return null;
  }
  return { r0, c0, r1, c1 };
}
