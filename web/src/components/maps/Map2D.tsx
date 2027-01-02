import { useMemo, useState } from 'react';
import { useMaps, type MapDoc } from '../../store/mapStore';
import { toPhys } from '../../lib/convert';
import { SERIES_COLORS } from '../../lib/colors';
import { sampleGrid } from '../../lib/interp';
import { emptySelection, withRect } from '../../lib/selection';
import { useLivePointer } from '../../hooks/useLivePointer';
import { useSize } from '../../hooks/useSize';
import { formatAxisValue } from './MapTable';

type Orientation = 'rows' | 'cols';

const M = {
  left: 56,
  right: 70,
  top: 12,
  bottom: 34,
};

function niceTicks(lo: number, hi: number, count: number): number[] {
  if (hi <= lo) {
    return [lo];
  }
  const raw = (hi - lo) / count;
  const mag = Math.pow(10, Math.floor(Math.log10(raw)));
  const norm = raw / mag;
  let step = mag;
  if (norm > 5) {
    step = 10 * mag;
  } else if (norm > 2) {
    step = 5 * mag;
  } else if (norm > 1) {
    step = 2 * mag;
  }
  const ticks: number[] = [];
  for (let v = Math.ceil(lo / step) * step; v <= hi + step * 1e-9; v += step) {
    ticks.push(Number(v.toFixed(10)));
  }
  return ticks;
}

// One curve per row (values along X) or per column (values along Y).
export function Map2D({ doc }: { doc: MapDoc }) {
  const [orientation, setOrientation] = useState<Orientation>('rows');
  const [showOriginal, setShowOriginal] = useState(true);
  const setSelection = useMaps((s) => s.setSelection);
  const { ref, width, height } = useSize<HTMLDivElement>();
  const { pos } = useLivePointer(doc);

  const { info } = doc;
  const phys = useMemo(
    () => doc.raw.map((row) => row.map((v) => toPhys(info, v))),
    [doc.raw, info],
  );
  const orig = useMemo(
    () => doc.original.map((row) => row.map((v) => toPhys(info, v))),
    [doc.original, info],
  );

  const alongRows = orientation === 'rows' || info.rows === 1;
  const axis = alongRows ? doc.x : doc.y;
  const other = alongRows ? doc.y : doc.x;
  const nCurves = alongRows ? info.rows : info.cols;
  const nPoints = alongRows ? info.cols : info.rows;
  const at = (grid: number[][], curve: number, i: number) =>
    alongRows ? grid[curve][i] : grid[i][curve];
  const cellOf = (curve: number, i: number) =>
    alongRows ? { r: curve, c: i } : { r: i, c: curve };

  let lo = Infinity;
  let hi = -Infinity;
  for (const grid of [phys, orig]) {
    for (const row of grid) {
      for (const v of row) {
        lo = Math.min(lo, v);
        hi = Math.max(hi, v);
      }
    }
  }
  if (hi === lo) {
    hi = lo + 1;
  }
  const pad = (hi - lo) * 0.06;
  lo -= pad;
  hi += pad;

  const w = Math.max(width, 200);
  const h = Math.max(height - 34, 160);
  const plotW = w - M.left - M.right;
  const plotH = h - M.top - M.bottom;
  const a0 = axis.values[0];
  const a1 = axis.values[axis.values.length - 1];
  const sx = (v: number) => M.left + (a1 === a0 ? plotW / 2 : ((v - a0) / (a1 - a0)) * plotW);
  const sy = (v: number) => M.top + (1 - (v - lo) / (hi - lo)) * plotH;

  const onPoint = (e: React.MouseEvent, curve: number, i: number) => {
    e.preventDefault();
    const cell = cellOf(curve, i);
    const additive = e.ctrlKey || e.metaKey;
    const base = additive ? doc.sel : emptySelection(info.rows, info.cols);
    const value = additive ? !doc.sel[cell.r][cell.c] : true;
    setSelection(
      info.id,
      withRect(base, { r0: cell.r, c0: cell.c, r1: cell.r, c1: cell.c }, value),
      cell,
    );
  };

  const onCurve = (e: React.MouseEvent, curve: number) => {
    const base = e.ctrlKey || e.metaKey ? doc.sel : emptySelection(info.rows, info.cols);
    const rect = alongRows
      ? { r0: curve, c0: 0, r1: curve, c1: info.cols - 1 }
      : { r0: 0, c0: curve, r1: info.rows - 1, c1: curve };
    setSelection(info.id, withRect(base, rect, true), cellOf(curve, 0));
  };

  // Curve labels on the right are skipped when they would overlap.
  const labelOrder = Array.from({ length: nCurves }, (_, k) => k).sort(
    (a, b) => sy(at(phys, a, nPoints - 1)) - sy(at(phys, b, nPoints - 1)),
  );
  const labelled = new Set<number>();
  let lastLabelY = -Infinity;
  for (const k of labelOrder) {
    const y = sy(at(phys, k, nPoints - 1));
    if (y - lastLabelY >= 12) {
      labelled.add(k);
      lastLabelY = y;
    }
  }

  // Same idea for the X axis tick labels.
  const tickEvery = Math.max(1, Math.ceil(36 / (plotW / Math.max(1, nPoints - 1))));

  const curves: React.ReactNode[] = [];
  for (let k = 0; k < nCurves; k++) {
    const color = SERIES_COLORS[k % SERIES_COLORS.length];
    const pts: string[] = [];
    const origPts: string[] = [];
    let differs = false;
    for (let i = 0; i < nPoints; i++) {
      pts.push(`${sx(axis.values[i]).toFixed(1)},${sy(at(phys, k, i)).toFixed(1)}`);
      origPts.push(`${sx(axis.values[i]).toFixed(1)},${sy(at(orig, k, i)).toFixed(1)}`);
      if (at(phys, k, i) !== at(orig, k, i)) {
        differs = true;
      }
    }
    const lastY = sy(at(phys, k, nPoints - 1));
    curves.push(
      <g key={k}>
        {showOriginal && differs && (
          <polyline
            points={origPts.join(' ')}
            fill="none"
            stroke={color}
            strokeOpacity={0.5}
            strokeDasharray="4 4"
          />
        )}
        <polyline
          points={pts.join(' ')}
          fill="none"
          stroke={color}
          strokeWidth={1.6}
        />
        {Array.from({ length: nPoints }, (_, i) => {
          const cell = cellOf(k, i);
          const selected = doc.sel[cell.r][cell.c];
          return (
            <circle
              key={i}
              cx={sx(axis.values[i])}
              cy={sy(at(phys, k, i))}
              r={selected ? 5 : 3.2}
              fill={selected ? 'var(--sel)' : color}
              stroke={selected ? '#000' : 'none'}
              style={{ cursor: 'pointer' }}
              onMouseDown={(e) => onPoint(e, k, i)}
            >
              <title>
                {`${axis.name} ${axis.values[i]} · ${other.name} ${other.values[k]}\n`}
                {`${at(phys, k, i).toFixed(info.decimals)} ${info.unit}`}
              </title>
            </circle>
          );
        })}
        {nCurves > 1 && labelled.has(k) && (
          <text
            x={w - M.right + 6}
            y={lastY + 4}
            fill={color}
            fontSize={11}
            style={{ cursor: 'pointer' }}
            onMouseDown={(e) => onCurve(e, k)}
          >
            {formatAxisValue(other.values[k], other.values)}
          </text>
        )}
      </g>,
    );
  }

  // Live pointer: vertical marker at the live axis value and the interpolated point.
  let live: React.ReactNode = null;
  if (pos) {
    const fi = alongRows ? pos.fc : pos.fr;
    const i0 = Math.floor(fi);
    const i1 = Math.min(i0 + 1, axis.values.length - 1);
    const axisValue = axis.values[i0] + (axis.values[i1] - axis.values[i0]) * (fi - i0);
    const value = sampleGrid(phys, pos.fr, pos.fc);
    live = (
      <g pointerEvents="none">
        <line
          x1={sx(axisValue)}
          x2={sx(axisValue)}
          y1={M.top}
          y2={M.top + plotH}
          stroke="var(--live)"
          strokeOpacity={0.6}
          strokeDasharray="3 3"
        />
        <circle
          cx={sx(axisValue)}
          cy={sy(value)}
          r={6}
          fill="rgba(255,79,216,0.35)"
          stroke="var(--live)"
          strokeWidth={2}
        />
      </g>
    );
  }

  const yTicks = niceTicks(lo, hi, 6);

  return (
    <div className="view2d" ref={ref}>
      <div className="view2d-controls">
        {info.rows > 1 && (
          <div className="seg">
            <button
              className={orientation === 'rows' ? 'active' : ''}
              onClick={() => setOrientation('rows')}
            >
              Courbes selon {doc.x.name}
            </button>
            <button
              className={orientation === 'cols' ? 'active' : ''}
              onClick={() => setOrientation('cols')}
            >
              Courbes selon {doc.y.name}
            </button>
          </div>
        )}
        <label>
          <input
            type="checkbox"
            checked={showOriginal}
            onChange={(e) => setShowOriginal(e.target.checked)}
          />{' '}
          Original en pointillés
        </label>
      </div>
      <svg width={w} height={h}>
        {yTicks.map((t) => (
          <g key={t}>
            <line
              x1={M.left}
              x2={M.left + plotW}
              y1={sy(t)}
              y2={sy(t)}
              stroke="var(--border)"
            />
            <text
              x={M.left - 6}
              y={sy(t) + 4}
              fill="var(--text-dim)"
              fontSize={11}
              textAnchor="end"
            >
              {t}
            </text>
          </g>
        ))}
        {axis.values.map((v, i) => (i % tickEvery !== 0 && i !== nPoints - 1) ? null : (
          <text
            key={i}
            x={sx(v)}
            y={M.top + plotH + 16}
            fill="var(--text-dim)"
            fontSize={10}
            textAnchor="middle"
          >
            {formatAxisValue(v, axis.values)}
          </text>
        ))}
        <text
          x={M.left + plotW / 2}
          y={h - 4}
          fill="var(--text-dim)"
          fontSize={11}
          textAnchor="middle"
        >
          {axis.name} ({axis.unit})
        </text>
        <text
          x={12}
          y={M.top + plotH / 2}
          fill="var(--text-dim)"
          fontSize={11}
          textAnchor="middle"
          transform={`rotate(-90 12 ${M.top + plotH / 2})`}
        >
          {info.unit}
        </text>
        {curves}
        {live}
      </svg>
    </div>
  );
}
