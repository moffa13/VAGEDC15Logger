import { useLivePointer } from '../../hooks/useLivePointer';
import type { MapDoc } from '../../store/mapStore';
import { CELL_H, CELL_W, HEAD_W } from './tableGeometry';

// Live pointer drawn on top of the table: the interpolated operating point,
// the 2x2 cells it is reading from, and a fading trail of recent positions.
// Kept as its own component so live frames only re-render this overlay.
export function LiveOverlay({ doc }: { doc: MapDoc }) {
  const { pos, trail } = useLivePointer(doc);
  if (!pos) {
    return null;
  }

  const px = (fc: number) => HEAD_W + (fc + 0.5) * CELL_W;
  const py = (fr: number) => CELL_H + (fr + 0.5) * CELL_H;

  const r0 = Math.floor(pos.fr);
  const c0 = Math.floor(pos.fc);
  const r1 = Math.min(Math.ceil(pos.fr), doc.info.rows - 1);
  const c1 = Math.min(Math.ceil(pos.fc), doc.info.cols - 1);

  const points = trail.map((p) => `${px(p.fc).toFixed(1)},${py(p.fr).toFixed(1)}`).join(' ');

  return (
    <>
      <div
        className="live-cell"
        style={{
          left: HEAD_W + c0 * CELL_W,
          top: CELL_H + r0 * CELL_H,
          width: (c1 - c0 + 1) * CELL_W,
          height: (r1 - r0 + 1) * CELL_H,
        }}
      />
      <svg className="live-trail">
        <polyline
          points={points}
          fill="none"
          stroke="var(--live)"
          strokeWidth={2}
          strokeOpacity={0.45}
          strokeLinejoin="round"
        />
      </svg>
      <div
        className="live-pointer"
        style={{
          left: px(pos.fc),
          top: py(pos.fr),
        }}
      />
    </>
  );
}
