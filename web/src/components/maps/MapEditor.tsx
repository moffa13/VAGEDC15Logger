import { useEffect, useMemo, useRef, useState } from 'react';
import { useMaps, modifiedCount, type MapDoc } from '../../store/mapStore';
import { useSettings } from '../../store/settingsStore';
import { applyMapOp, type MapOp } from '../../lib/mapOps';
import { formatHex, toPhys } from '../../lib/convert';
import { sampleGrid } from '../../lib/interp';
import {
  countSelected,
  emptySelection,
  normRect,
  selectionBounds,
  withRect,
  type Cell,
} from '../../lib/selection';
import { useLivePointer } from '../../hooks/useLivePointer';
import { MapTable, type ValueMode } from './MapTable';
import { Map2D } from './Map2D';
import { Map3D } from './Map3D';
import { Toolbar } from './Toolbar';

type ViewMode = 'table' | '2d' | '3d' | 'table+2d' | 'table+3d';

interface PendingConfirm {
  op: MapOp;
  maxPct: number;
  cells: number;
}

function defaultStep(unit: string): string {
  if (unit === 'mbar' || unit === 'rpm') {
    return '50';
  }
  if (unit.startsWith('°')) {
    return '0.5';
  }
  return '1';
}

function isTyping(target: EventTarget | null): boolean {
  if (!(target instanceof HTMLElement)) {
    return false;
  }
  const tag = target.tagName;
  return tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT' || target.isContentEditable;
}

// Biggest relative change (in %) an operation would cause, and how many cells it touches.
function previewChange(doc: MapDoc, op: MapOp): { maxPct: number; cells: number } {
  const next = applyMapOp(
    {
      info: doc.info,
      xValues: doc.x.values,
      yValues: doc.y.values,
    },
    doc.raw,
    doc.sel,
    op,
  );
  let maxPct = 0;
  let cells = 0;
  for (let r = 0; r < next.length; r++) {
    for (let c = 0; c < next[r].length; c++) {
      if (next[r][c] === doc.raw[r][c]) {
        continue;
      }
      cells++;
      const before = toPhys(doc.info, doc.raw[r][c]);
      const after = toPhys(doc.info, next[r][c]);
      const pct = before === 0 ? 100 : Math.abs((after - before) / before) * 100;
      maxPct = Math.max(maxPct, pct);
    }
  }
  return { maxPct, cells };
}

function SelectionStats({ doc }: { doc: MapDoc }) {
  const n = countSelected(doc.sel);
  if (n === 0) {
    return <span>Aucune sélection</span>;
  }
  let min = Infinity;
  let max = -Infinity;
  let sum = 0;
  for (let r = 0; r < doc.raw.length; r++) {
    for (let c = 0; c < doc.raw[r].length; c++) {
      if (doc.sel[r][c]) {
        const v = toPhys(doc.info, doc.raw[r][c]);
        min = Math.min(min, v);
        max = Math.max(max, v);
        sum += v;
      }
    }
  }
  const d = doc.info.decimals;
  return (
    <>
      <span>
        Sélection <b>{n}</b>
      </span>
      <span>
        min <b>{min.toFixed(d)}</b>
      </span>
      <span>
        max <b>{max.toFixed(d)}</b>
      </span>
      <span>
        moy <b>{(sum / n).toFixed(d)}</b>
      </span>
    </>
  );
}

function LiveReadout({ doc }: { doc: MapDoc }) {
  const { pos } = useLivePointer(doc);
  if (!pos) {
    return null;
  }
  const phys = doc.raw.map((row) => row.map((v) => toPhys(doc.info, v)));
  const value = sampleGrid(phys, pos.fr, pos.fc);
  return (
    <span style={{ color: 'var(--live)' }}>
      ● Live
      {pos.xv !== null && doc.info.cols > 1 && ` ${doc.x.name} ${pos.xv.toFixed(0)}`}
      {pos.yv !== null && doc.info.rows > 1 && ` · ${doc.y.name} ${pos.yv.toFixed(0)}`}
      {` → ${value.toFixed(doc.info.decimals)} ${doc.info.unit}`}
    </span>
  );
}

function SingleValue({ doc, requestOp }: { doc: MapDoc; requestOp: (op: MapOp) => void }) {
  const value = toPhys(doc.info, doc.raw[0][0]);
  const orig = toPhys(doc.info, doc.original[0][0]);
  const [text, setText] = useState(value.toFixed(doc.info.decimals));
  useEffect(() => {
    setText(value.toFixed(doc.info.decimals));
  }, [value, doc.info.decimals]);
  return (
    <div className="single-value">
      <div className="big">
        {value.toFixed(doc.info.decimals)} <small>{doc.info.unit}</small>
      </div>
      <p style={{ color: 'var(--text-dim)' }}>
        Original : {orig.toFixed(doc.info.decimals)} {doc.info.unit} · brut {doc.raw[0][0]}
      </p>
      <div className="tool-group" style={{ justifyContent: 'center' }}>
        <input
          type="number"
          step="any"
          value={text}
          onChange={(e) => setText(e.target.value)}
          onKeyDown={(e) => {
            if (e.key === 'Enter' && Number.isFinite(Number(text))) {
              requestOp({ kind: 'set', value: Number(text) });
            }
          }}
        />
        <button
          className="primary"
          onClick={() => requestOp({ kind: 'set', value: Number(text) })}
        >
          Appliquer
        </button>
      </div>
    </div>
  );
}

export function MapEditor() {
  const currentId = useMaps((s) => s.currentId);
  const doc = useMaps((s) => (s.currentId ? s.docs[s.currentId] : undefined));
  const openingId = useMaps((s) => s.openingId);
  const openError = useMaps((s) => s.openError);
  const reload = useMaps((s) => s.reload);
  const apply = useMaps((s) => s.apply);
  const settings = useSettings((s) => s.settings);

  const [mode, setMode] = useState<ValueMode>('phys');
  const [view, setView] = useState<ViewMode>('table+3d');
  const [steps, setSteps] = useState<Record<string, string>>({});
  const [confirm, setConfirm] = useState<PendingConfirm | null>(null);
  const leadRef = useRef<Cell | null>(null);

  const id = doc?.info.id;
  const valueText = id ? steps[id] ?? defaultStep(doc.info.unit) : '1';
  const setValueText = (v: string) => {
    if (id) {
      setSteps({
        ...steps,
        [id]: v,
      });
    }
  };
  const hasSelection = doc ? countSelected(doc.sel) > 0 : false;
  const isSingle = doc ? doc.info.rows * doc.info.cols === 1 : false;

  // A 1x1 map is always fully selected.
  useEffect(() => {
    if (doc && isSingle && !doc.sel[0][0]) {
      useMaps.getState().selectAll(doc.info.id);
    }
  }, [doc, isSingle]);

  useEffect(() => {
    leadRef.current = doc?.anchor ?? null;
  }, [doc?.anchor]);

  const requestOp = (op: MapOp) => {
    const d = id ? useMaps.getState().docs[id] : undefined;
    if (!d || countSelected(d.sel) === 0) {
      return;
    }
    const threshold = useSettings.getState().settings.confirmAbovePct;
    if (threshold > 0 && op.kind !== 'restore') {
      const { maxPct, cells } = previewChange(d, op);
      if (maxPct > threshold) {
        setConfirm({ op, maxPct, cells });
        return;
      }
    }
    apply(d.info.id, op);
  };

  // Keyboard shortcuts.
  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      if (!id || isTyping(e.target) || confirm) {
        return;
      }
      const d = useMaps.getState().docs[id];
      if (!d) {
        return;
      }
      const store = useMaps.getState();
      const ctrl = e.ctrlKey || e.metaKey;
      const key = e.key.toLowerCase();
      const value = Number(valueText.replace(',', '.'));

      if (ctrl && key === 'a') {
        e.preventDefault();
        store.selectAll(id);
      } else if (ctrl && key === 'z' && !e.shiftKey) {
        e.preventDefault();
        store.undo(id);
      } else if (ctrl && (key === 'y' || (key === 'z' && e.shiftKey))) {
        e.preventDefault();
        store.redo(id);
      } else if (e.key === 'Escape') {
        store.clearSelection(id);
      } else if (!ctrl && (e.key === '+' || e.code === 'NumpadAdd') && Number.isFinite(value)) {
        e.preventDefault();
        requestOp({ kind: 'add', value });
      } else if (!ctrl && (e.key === '-' || e.code === 'NumpadSubtract') && Number.isFinite(value)) {
        e.preventDefault();
        requestOp({ kind: 'sub', value });
      } else if (!ctrl && key === 's') {
        requestOp({
          kind: 'smooth',
          strength: settings.smoothStrength,
          passes: settings.smoothPasses,
        });
      } else if (!ctrl && key === 'h') {
        requestOp({ kind: 'interpH' });
      } else if (!ctrl && key === 'v') {
        requestOp({ kind: 'interpV' });
      } else if (!ctrl && key === 'b') {
        requestOp({ kind: 'interpBi' });
      } else if (e.key.startsWith('Arrow')) {
        e.preventDefault();
        const { rows, cols } = d.info;
        const lead = leadRef.current ?? d.anchor ?? { r: 0, c: 0 };
        const next = { ...lead };
        if (e.key === 'ArrowUp') {
          next.r = Math.max(0, next.r - 1);
        } else if (e.key === 'ArrowDown') {
          next.r = Math.min(rows - 1, next.r + 1);
        } else if (e.key === 'ArrowLeft') {
          next.c = Math.max(0, next.c - 1);
        } else {
          next.c = Math.min(cols - 1, next.c + 1);
        }
        const empty = emptySelection(rows, cols);
        if (e.shiftKey && d.anchor) {
          store.setSelection(id, withRect(empty, normRect(d.anchor, next), true));
          leadRef.current = next;
        } else {
          store.setSelection(id, withRect(empty, normRect(next, next), true), next);
          leadRef.current = next;
        }
      }
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  });

  // Clipboard: copy the selection bounding box as tab separated values,
  // paste a block at the top-left corner of the selection (Excel compatible).
  useEffect(() => {
    const onCopy = (e: ClipboardEvent) => {
      if (!id || isTyping(e.target)) {
        return;
      }
      const d = useMaps.getState().docs[id];
      const b = d ? selectionBounds(d.sel) : null;
      if (!d || !b) {
        return;
      }
      const lines: string[] = [];
      for (let r = b.r0; r <= b.r1; r++) {
        const cells: string[] = [];
        for (let c = b.c0; c <= b.c1; c++) {
          cells.push(toPhys(d.info, d.raw[r][c]).toFixed(d.info.decimals));
        }
        lines.push(cells.join('\t'));
      }
      e.clipboardData?.setData('text/plain', lines.join('\n'));
      e.preventDefault();
    };
    const onPaste = (e: ClipboardEvent) => {
      if (!id || isTyping(e.target)) {
        return;
      }
      const d = useMaps.getState().docs[id];
      const b = d ? selectionBounds(d.sel) : null;
      const text = e.clipboardData?.getData('text/plain');
      if (!d || !b || !text) {
        return;
      }
      const values = text
        .trim()
        .split(/\r?\n/)
        .map((line) => line.split(/\t|;/).map((s) => Number(s.trim().replace(',', '.'))));
      e.preventDefault();
      requestOp({
        kind: 'paste',
        r0: b.r0,
        c0: b.c0,
        values,
      });
    };
    document.addEventListener('copy', onCopy);
    document.addEventListener('paste', onPaste);
    return () => {
      document.removeEventListener('copy', onCopy);
      document.removeEventListener('paste', onPaste);
    };
  });

  const modified = useMemo(() => (doc ? modifiedCount(doc) : 0), [doc]);

  if (!currentId) {
    return (
      <div className="editor-empty">
        <p>Sélectionne une map dans la liste.</p>
      </div>
    );
  }
  if (openingId === currentId && !doc) {
    return <div className="editor-empty">Lecture de la map…</div>;
  }
  if (!doc) {
    return (
      <div className="editor-empty">
        <p className="error-box">{openError ?? 'Map indisponible'}</p>
        <button onClick={() => void reload(currentId)}>Réessayer</button>
      </div>
    );
  }

  const { info } = doc;
  const showTable = view === 'table' || view === 'table+2d' || view === 'table+3d';
  const show2d = view === '2d' || view === 'table+2d';
  const show3d = view === '3d' || view === 'table+3d';

  const onReload = () => {
    if (modified > 0) {
      const ok = window.confirm(
        'Recharger la map depuis le calculateur ? Les modifications locales seront perdues.',
      );
      if (!ok) {
        return;
      }
    }
    void reload(info.id);
  };

  return (
    <div className="editor">
      <div className="editor-head">
        <div className="editor-title">
          <h2>{info.name}</h2>
          {info.description && <p>{info.description}</p>}
          <div className="meta">
            {formatHex(info.address)} · {info.cols}×{info.rows} · {info.dataType} · ×{info.factor}
            {info.offset !== 0 && ` ${info.offset > 0 ? '+' : ''}${info.offset}`} · {info.unit}
            {info.min !== undefined && info.max !== undefined && ` · bornes ${info.min} … ${info.max}`}
          </div>
        </div>
        <div className="controls">
          <div className="seg">
            <button className={mode === 'phys' ? 'active' : ''} onClick={() => setMode('phys')}>
              Physique
            </button>
            <button className={mode === 'raw' ? 'active' : ''} onClick={() => setMode('raw')}>
              Brut
            </button>
            <button className={mode === 'delta' ? 'active' : ''} onClick={() => setMode('delta')}>
              Δ original
            </button>
          </div>
          {!isSingle && (
            <div className="seg">
              <button className={view === 'table' ? 'active' : ''} onClick={() => setView('table')}>
                Tableau
              </button>
              <button className={view === '2d' ? 'active' : ''} onClick={() => setView('2d')}>
                2D
              </button>
              <button className={view === '3d' ? 'active' : ''} onClick={() => setView('3d')}>
                3D
              </button>
              <button className={view === 'table+2d' ? 'active' : ''} onClick={() => setView('table+2d')}>
                Tab + 2D
              </button>
              <button className={view === 'table+3d' ? 'active' : ''} onClick={() => setView('table+3d')}>
                Tab + 3D
              </button>
            </div>
          )}
          <button onClick={onReload} title="Relire la map depuis le calculateur">
            Recharger
          </button>
        </div>
      </div>

      <Toolbar
        doc={doc}
        valueText={valueText}
        setValueText={setValueText}
        hasSelection={hasSelection}
        requestOp={requestOp}
      />

      <div className="editor-body">
        {isSingle ? (
          <div className="pane">
            <SingleValue doc={doc} requestOp={requestOp} />
          </div>
        ) : (
          <>
            {showTable && (
              <div className="pane" style={{ flex: view === 'table' ? 1 : '0 1 auto' }}>
                <MapTable doc={doc} mode={mode} />
              </div>
            )}
            {show2d && (
              <div className="pane graph-pane">
                <Map2D doc={doc} />
              </div>
            )}
            {show3d && (
              <div className="pane graph-pane">
                <Map3D doc={doc} />
              </div>
            )}
          </>
        )}
      </div>

      <div className="editor-foot">
        <SelectionStats doc={doc} />
        <span>
          Modifiées <b>{modified}</b>
        </span>
        <LiveReadout doc={doc} />
        <span style={{ marginLeft: 'auto' }}>
          Double-clic : éditer · Ctrl+Entrée : toute la sélection · +/− · S lisser · H/V/B interpoler · Ctrl+C/V
        </span>
      </div>

      {confirm && (
        <div className="modal-back">
          <div className="modal">
            <h3>Modification importante</h3>
            <p>
              Cette opération change {confirm.cells} cellule{confirm.cells > 1 ? 's' : ''}, jusqu'à{' '}
              <b>{confirm.maxPct.toFixed(1)} %</b> sur une cellule (seuil réglé à{' '}
              {settings.confirmAbovePct} %).
            </p>
            <p style={{ color: 'var(--text-dim)' }}>
              En live tuning, la modification part directement dans la RAM du calculateur.
            </p>
            <div className="actions">
              <button onClick={() => setConfirm(null)}>Annuler</button>
              <button
                className="danger"
                autoFocus
                onClick={() => {
                  apply(info.id, confirm.op);
                  setConfirm(null);
                }}
              >
                Appliquer
              </button>
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
