// Color helpers shared by the table, the 2D and the 3D views.

// t in [0, 1] -> blue (low) .. green .. yellow .. red (high).
export function heatHue(t: number): number {
  const k = Math.max(0, Math.min(1, t));
  return 230 - 230 * k;
}

export function heatCss(t: number, lightness = 34): string {
  return `hsl(${heatHue(t).toFixed(0)}, 60%, ${lightness}%)`;
}

// Same palette as RGB in [0, 1], used for Three.js vertex colors.
export function heatRgb(t: number): [number, number, number] {
  return hslToRgb(heatHue(t) / 360, 0.75, 0.5);
}

// Relative change in % -> red for increases, blue for decreases, gray for none.
export function diffCss(pct: number): string {
  if (pct === 0) {
    return 'hsl(220, 8%, 20%)';
  }
  const k = Math.min(1, Math.abs(pct) / 30);
  const hue = pct > 0 ? 5 : 215;
  return `hsl(${hue}, ${(40 + 40 * k).toFixed(0)}%, ${(20 + 20 * k).toFixed(0)}%)`;
}

// Distinct colors for chart lines and curve sets.
export const SERIES_COLORS = [
  '#4fa3ff',
  '#ff9f43',
  '#3fbf6f',
  '#e5534b',
  '#b884ff',
  '#2dd4bf',
  '#f472b6',
  '#facc15',
  '#94a3b8',
  '#a3e635',
  '#fb7185',
];

function hslToRgb(h: number, s: number, l: number): [number, number, number] {
  const q = l < 0.5 ? l * (1 + s) : l + s - l * s;
  const p = 2 * l - q;
  const hue = (t: number) => {
    let x = t;
    if (x < 0) {
      x += 1;
    }
    if (x > 1) {
      x -= 1;
    }
    if (x < 1 / 6) {
      return p + (q - p) * 6 * x;
    }
    if (x < 1 / 2) {
      return q;
    }
    if (x < 2 / 3) {
      return p + (q - p) * (2 / 3 - x) * 6;
    }
    return p;
  };
  return [hue(h + 1 / 3), hue(h), hue(h - 1 / 3)];
}
