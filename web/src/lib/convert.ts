import type { DataType, MapInfo } from '../api/types';

// Raw integer range of each storage type.
export function rawRange(dataType: DataType): [number, number] {
  switch (dataType) {
    case 'u8':
      return [0, 255];
    case 's8':
      return [-128, 127];
    case 'u16':
      return [0, 65535];
    case 's16':
      return [-32768, 32767];
  }
}

export function toPhys(info: MapInfo, raw: number): number {
  return raw * info.factor + info.offset;
}

// Converts a physical value back to raw, rounding to the nearest step
// and clamping to both the storage type and the optional map bounds.
export function toRaw(info: MapInfo, phys: number): number {
  let p = phys;
  if (info.min !== undefined && p < info.min) {
    p = info.min;
  }
  if (info.max !== undefined && p > info.max) {
    p = info.max;
  }
  const [lo, hi] = rawRange(info.dataType);
  let raw = Math.round((p - info.offset) / info.factor);
  if (raw < lo) {
    raw = lo;
  }
  if (raw > hi) {
    raw = hi;
  }
  return raw;
}

export function gridToPhys(info: MapInfo, raw: number[][]): number[][] {
  return raw.map((row) => row.map((v) => toPhys(info, v)));
}

export function formatValue(v: number, decimals: number): string {
  return v.toFixed(decimals);
}

export function formatHex(address: number): string {
  return '0x' + address.toString(16).toUpperCase().padStart(5, '0');
}

export function cloneGrid(grid: number[][]): number[][] {
  return grid.map((row) => row.slice());
}
