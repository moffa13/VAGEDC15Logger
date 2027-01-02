import { useEffect, useMemo, useRef, useState } from 'react';
import { useMaps, type MapDoc } from '../../store/mapStore';
import { toPhys } from '../../lib/convert';
import { diffCss, heatCss } from '../../lib/colors';
import {
  emptySelection,
  normRect,
  withRect,
  type Cell,
  type Selection,
} from '../../lib/selection';
import { LiveOverlay } from './LiveOverlay';
import { CELL_W, HEAD_W } from './tableGeometry';

export type ValueMode = 'phys' | 'raw' | 'delta';

interface Props {
  doc: MapDoc;
  mode: ValueMode;
}

interface DragState {
  start: Cell;
  base: Selection;
}

export function formatAxisValue(v: number, values: number[]): string {
  const allInt = values.every((x) => Number.isInteger(x));
  if (allInt) {
    return String(v);
  }
  return v.toFixed(Math.abs(v) >= 100 ? 0 : 2);
}

export function MapTable({ doc, mode }: Props) {
  const setSelection = useMaps((s) => s.setSelection);
  const apply = useMaps((s) => s.apply);
  const drag = useRef<DragState | null>(null);
  const [editing, setEditing] = useState<Cell | null>(null);
  const [editText, setEditText] = useState('');

  const { info } = doc;
  const id = info.id;

  const phys = useMemo(
    () => doc.raw.map((row) => row.map((v) => toPhys(info, v))),
    [doc.raw, info],
  );
  const origPhys = useMemo(
    () => doc.original.map((row) => row.map((v) => toPhys(info, v))),
    [doc.original, info],
  );

  // Color scale spans both the working and the original values so colors
  // stay comparable while editing.
  const [lo, hi] = useMemo(() => {
    let a = Infinity;
    let b = -Infinity;
    for (const grid of [phys, origPhys]) {
      for (const row of grid) {
        for (const v of row) {
          a = Math.min(a, v);
          b = Math.max(b, v);
        }
      }
    }
    return [a, b];
  }, [phys, origPhys]);

  useEffect(() => {
    const up = () => {
      drag.current = null;
    };
    window.addEventListener('mouseup', up);
    return () => window.removeEventListener('mouseup', up);
  }, []);

  const rect = (a: Cell, b: Cell) => normRect(a, b);

  const onCellDown = (e: React.MouseEvent, r: number, c: number) => {
    if (e.button !== 0) {
      return;
    }
    e.preventDefault();
    const cell = { r, c };
    const additive = e.ctrlKey || e.metaKey;

    if (e.shiftKey && doc.anchor) {
      const base = additive ? doc.sel : emptySelection(info.rows, info.cols);
      setSelection(id, withRect(base, rect(doc.anchor, cell), true));
      drag.current = {
        start: doc.anchor,
        base,
      };
      return;
    }
    if (additive && doc.sel[r][c]) {
      // Ctrl+click on a selected cell removes it.
      setSelection(id, withRect(doc.sel, rect(cell, cell), false), cell);
      drag.current = null;
      return;
    }
    const base = additive ? doc.sel : emptySelection(info.rows, info.cols);
    setSelection(id, withRect(base, rect(cell, cell), true), cell);
    drag.current = {
      start: cell,
      base,
    };
  };

  const onCellEnter = (r: number, c: number) => {
    const d = drag.current;
    if (!d) {
      return;
    }
    setSelection(id, withRect(d.base, rect(d.start, { r, c }), true));
  };

  const selectLine = (e: React.MouseEvent, r0: number, c0: number, r1: number, c1: number) => {
    const base = e.ctrlKey || e.metaKey ? doc.sel : emptySelection(info.rows, info.cols);
    setSelection(
      id,
      withRect(base, { r0, c0, r1, c1 }, true),
      { r: r0, c: c0 },
    );
  };

  const startEdit = (r: number, c: number) => {
    setEditing({ r, c });
    setEditText(
      mode === 'raw'
        ? String(doc.raw[r][c])
        : phys[r][c].toFixed(info.decimals),
    );
  };

  const commitEdit = (allSelected: boolean) => {
    if (!editing) {
      return;
    }
    const value = Number(editText.replace(',', '.'));
    if (Number.isFinite(value)) {
      const physValue = mode === 'raw' ? toPhys(info, value) : value;
      if (!allSelected || !doc.sel[editing.r][editing.c]) {
        const single = withRect(
          emptySelection(info.rows, info.cols),
          rect(editing, editing),
          true,
        );
        setSelection(id, single, editing);
      }
      apply(id, { kind: 'set', value: physValue });
    }
    setEditing(null);
  };

  const cellText = (r: number, c: number): string => {
    if (mode === 'raw') {
      return String(doc.raw[r][c]);
    }
    if (mode === 'delta') {
      const o = origPhys[r][c];
      const d = phys[r][c] - o;
      if (d === 0) {
        return '·';
      }
      if (o === 0) {
        return (d > 0 ? '+' : '') + d.toFixed(info.decimals);
      }
      const pct = (d / Math.abs(o)) * 100;
      return (pct > 0 ? '+' : '') + pct.toFixed(1) + '%';
    }
    return phys[r][c].toFixed(info.decimals);
  };

  const cellBg = (r: number, c: number): string => {
    if (mode === 'delta') {
      const o = origPhys[r][c];
      const d = phys[r][c] - o;
      const pct = o === 0 ? (d === 0 ? 0 : Math.sign(d) * 100) : (d / Math.abs(o)) * 100;
      return diffCss(pct);
    }
    const t = hi > lo ? (phys[r][c] - lo) / (hi - lo) : 0.5;
    return heatCss(t, doc.sel[r][c] ? 44 : 32);
  };

  const cells: React.ReactNode[] = [];

  // Header row: corner + X axis.
  cells.push(
    <div
      key="corner"
      className="corner"
      title="Tout sélectionner"
      onMouseDown={(e) => selectLine(e, 0, 0, info.rows - 1, info.cols - 1)}
    >
      {info.rows > 1 ? 'Y \\ X' : 'X'}
    </div>,
  );
  for (let c = 0; c < info.cols; c++) {
    cells.push(
      <div
        key={`hx${c}`}
        className="hx"
        title="Sélectionner la colonne"
        onMouseDown={(e) => selectLine(e, 0, c, info.rows - 1, c)}
      >
        {formatAxisValue(doc.x.values[c], doc.x.values)}
      </div>,
    );
  }

  for (let r = 0; r < info.rows; r++) {
    cells.push(
      <div
        key={`hy${r}`}
        className="hy"
        title="Sélectionner la ligne"
        onMouseDown={(e) => selectLine(e, r, 0, r, info.cols - 1)}
      >
        {info.rows > 1 ? formatAxisValue(doc.y.values[r], doc.y.values) : ''}
      </div>,
    );
    for (let c = 0; c < info.cols; c++) {
      const isEditing = editing && editing.r === r && editing.c === c;
      const classes = ['cell'];
      if (doc.sel[r][c]) {
        classes.push('selected');
      }
      if (doc.raw[r][c] !== doc.original[r][c]) {
        classes.push('modified');
      }
      cells.push(
        <div
          key={`c${r}_${c}`}
          className={classes.join(' ')}
          style={{ background: cellBg(r, c) }}
          onMouseDown={(e) => onCellDown(e, r, c)}
          onMouseEnter={() => onCellEnter(r, c)}
          onDoubleClick={() => startEdit(r, c)}
          title={
            `X ${doc.x.values[c]} ${doc.x.unit} · Y ${doc.y.values[r]} ${doc.y.unit}\n` +
            `Valeur ${phys[r][c].toFixed(info.decimals)} ${info.unit} (brut ${doc.raw[r][c]})\n` +
            `Original ${origPhys[r][c].toFixed(info.decimals)} ${info.unit}`
          }
        >
          {isEditing ? (
            <input
              className="cell-edit"
              autoFocus
              value={editText}
              onChange={(e) => setEditText(e.target.value)}
              onMouseDown={(e) => e.stopPropagation()}
              onBlur={() => setEditing(null)}
              onKeyDown={(e) => {
                if (e.key === 'Enter') {
                  commitEdit(e.ctrlKey || e.metaKey);
                } else if (e.key === 'Escape') {
                  setEditing(null);
                }
                e.stopPropagation();
              }}
            />
          ) : (
            cellText(r, c)
          )}
        </div>,
      );
    }
  }

  return (
    <div className="table-wrap">
      <div className="axis-names">
        <span>
          {info.rows > 1 ? `↓ ${doc.y.name} (${doc.y.unit})` : ''}
        </span>
        <span>
          {doc.x.name} ({doc.x.unit}) →
        </span>
      </div>
      <div
        className="grid"
        style={{
          gridTemplateColumns: `${HEAD_W}px repeat(${info.cols}, ${CELL_W}px)`,
        }}
      >
        {cells}
        <LiveOverlay doc={doc} />
      </div>
    </div>
  );
}
