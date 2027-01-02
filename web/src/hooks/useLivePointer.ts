import { useLive } from '../store/liveStore';
import type { MapDoc } from '../store/mapStore';
import { fracIndex } from '../lib/interp';
import type { LiveFrame } from '../api/types';

export interface PointerPos {
  // Fractional row / column index into the map.
  fr: number;
  fc: number;
  // Axis values that produced it.
  xv: number | null;
  yv: number | null;
}

export interface LivePointer {
  pos: PointerPos | null;
  trail: PointerPos[];
}

function project(doc: MapDoc, frame: LiveFrame): PointerPos | null {
  const xCh = doc.x.channel;
  const yCh = doc.y.channel;
  const xv = xCh !== undefined ? frame.values[xCh] : undefined;
  const yv = yCh !== undefined ? frame.values[yCh] : undefined;
  const hasX = doc.info.cols > 1;
  const hasY = doc.info.rows > 1;
  // A map axis without a bound channel (or missing in the frame) disables the pointer.
  if (hasX && xv === undefined) {
    return null;
  }
  if (hasY && yv === undefined) {
    return null;
  }
  return {
    fc: hasX && xv !== undefined ? fracIndex(doc.x.values, xv) : 0,
    fr: hasY && yv !== undefined ? fracIndex(doc.y.values, yv) : 0,
    xv: xv ?? null,
    yv: yv ?? null,
  };
}

// Position of the live operating point on a map, plus its recent trail.
export function useLivePointer(doc: MapDoc | undefined): LivePointer {
  const latest = useLive((s) => s.latest);
  const recent = useLive((s) => s.recent);
  if (!doc || !latest) {
    return {
      pos: null,
      trail: [],
    };
  }
  const trail: PointerPos[] = [];
  for (const f of recent) {
    const p = project(doc, f);
    if (p) {
      trail.push(p);
    }
  }
  return {
    pos: project(doc, latest),
    trail,
  };
}
