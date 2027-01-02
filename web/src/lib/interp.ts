// Axis lookup helpers shared by the live pointer, the mock ECU simulation and the editor.

// Returns a fractional index into a strictly increasing axis.
// Values outside the axis are clamped to the first / last breakpoint.
export function fracIndex(values: number[], v: number): number {
  const n = values.length;
  if (n <= 1) {
    return 0;
  }
  if (v <= values[0]) {
    return 0;
  }
  if (v >= values[n - 1]) {
    return n - 1;
  }
  let i = 0;
  while (i < n - 2 && v > values[i + 1]) {
    i++;
  }
  const span = values[i + 1] - values[i];
  if (span <= 0) {
    return i;
  }
  return i + (v - values[i]) / span;
}

// Bilinear interpolation on a grid addressed by fractional indices.
export function sampleGrid(grid: number[][], fr: number, fc: number): number {
  const rows = grid.length;
  const cols = grid[0].length;
  const r0 = Math.min(Math.floor(fr), rows - 1);
  const c0 = Math.min(Math.floor(fc), cols - 1);
  const r1 = Math.min(r0 + 1, rows - 1);
  const c1 = Math.min(c0 + 1, cols - 1);
  const tr = fr - r0;
  const tc = fc - c0;
  const top = grid[r0][c0] * (1 - tc) + grid[r0][c1] * tc;
  const bottom = grid[r1][c0] * (1 - tc) + grid[r1][c1] * tc;
  return top * (1 - tr) + bottom * tr;
}

// Full 2D lookup in physical units: x selects the column, y selects the row.
export function lookup(
  xAxis: number[],
  yAxis: number[],
  grid: number[][],
  x: number,
  y: number,
): number {
  const fc = fracIndex(xAxis, x);
  const fr = fracIndex(yAxis, y);
  return sampleGrid(grid, fr, fc);
}
