import { create } from 'zustand';
import type { Axis, CellWrite, MapInfo } from '../api/types';
import { getBackend } from '../services/backendService';
import { cloneGrid } from '../lib/convert';
import { applyMapOp, type MapOp } from '../lib/mapOps';
import { emptySelection, fullSelection, type Cell, type Selection } from '../lib/selection';
import { useLive } from './liveStore';
import { useSettings } from './settingsStore';

const UNDO_LIMIT = 200;

export interface MapDoc {
  info: MapInfo;
  x: Axis;
  y: Axis;
  // Working copy edited by the user.
  raw: number[][];
  // Reference values (flash / original file).
  original: number[][];
  // Last values known to be in ECU RAM.
  ram: number[][];
  undo: number[][][];
  redo: number[][][];
  sel: Selection;
  anchor: Cell | null;
  pushing: boolean;
  pushError: string | null;
}

interface MapStore {
  list: MapInfo[];
  listLoading: boolean;
  listError: string | null;
  docs: Record<string, MapDoc>;
  currentId: string | null;
  openingId: string | null;
  openError: string | null;

  loadList: () => Promise<void>;
  open: (id: string) => Promise<void>;
  reload: (id: string) => Promise<void>;
  setSelection: (id: string, sel: Selection, anchor?: Cell | null) => void;
  selectAll: (id: string) => void;
  clearSelection: (id: string) => void;
  apply: (id: string, op: MapOp) => void;
  undo: (id: string) => void;
  redo: (id: string) => void;
  pushRam: (id: string) => Promise<void>;
  // Re-reads what is in ECU RAM without touching the working copy.
  syncRam: () => Promise<void>;
  resetDocs: () => void;
}

const pushTimers = new Map<string, ReturnType<typeof setTimeout>>();

// Cells whose working value differs from what is known to be in RAM.
export function pendingCells(doc: MapDoc): CellWrite[] {
  const cells: CellWrite[] = [];
  for (let r = 0; r < doc.raw.length; r++) {
    for (let c = 0; c < doc.raw[r].length; c++) {
      if (doc.raw[r][c] !== doc.ram[r][c]) {
        cells.push({
          row: r,
          col: c,
          raw: doc.raw[r][c],
        });
      }
    }
  }
  return cells;
}

export function modifiedCount(doc: MapDoc): number {
  let n = 0;
  for (let r = 0; r < doc.raw.length; r++) {
    for (let c = 0; c < doc.raw[r].length; c++) {
      if (doc.raw[r][c] !== doc.original[r][c]) {
        n++;
      }
    }
  }
  return n;
}

function errorText(e: unknown): string {
  return e instanceof Error ? e.message : String(e);
}

export const useMaps = create<MapStore>((set, get) => {
  const patchDoc = (id: string, patch: Partial<MapDoc>) => {
    const doc = get().docs[id];
    if (!doc) {
      return;
    }
    set({
      docs: {
        ...get().docs,
        [id]: {
          ...doc,
          ...patch,
        },
      },
    });
  };

  const schedulePush = (id: string) => {
    const autoPush = useSettings.getState().settings.autoPushRam;
    const connected = useLive.getState().status.state === 'connected';
    if (!autoPush || !connected) {
      return;
    }
    const existing = pushTimers.get(id);
    if (existing) {
      clearTimeout(existing);
    }
    // Small debounce so holding a key down sends one batch instead of dozens.
    pushTimers.set(
      id,
      setTimeout(
        () => {
          pushTimers.delete(id);
          void get().pushRam(id);
        },
        150,
      ),
    );
  };

  return {
    list: [],
    listLoading: false,
    listError: null,
    docs: {},
    currentId: null,
    openingId: null,
    openError: null,

    loadList: async () => {
      set({
        listLoading: true,
        listError: null,
      });
      try {
        const list = await getBackend().listMaps();
        set({
          list,
          listLoading: false,
        });
      } catch (e) {
        set({
          listLoading: false,
          listError: errorText(e),
        });
      }
    },

    open: async (id) => {
      let doc = get().docs[id];
      if (doc) {
        set({
          currentId: id,
          openError: null,
        });
      }else{
        await get().reload(id);
      }

      doc = get().docs[id];
      if(doc)
        getBackend().watchAxes([doc.x.channel, doc.y.channel]);
    },

    reload: async (id) => {
      const info = get().list.find((m) => m.id === id);
      if (!info) {
        return;
      }
      set({
        openingId: id,
        openError: null,
        currentId: id,
      });
      try {
        const data = await getBackend().getMap(id);
        const doc: MapDoc = {
          info,
          x: data.x,
          y: data.y,
          raw: cloneGrid(data.raw),
          original: cloneGrid(data.original),
          ram: cloneGrid(data.raw),
          undo: [],
          redo: [],
          sel: emptySelection(info.rows, info.cols),
          anchor: null,
          pushing: false,
          pushError: null,
        };
        set({
          docs: {
            ...get().docs,
            [id]: doc,
          },
          openingId: null,
        });
      } catch (e) {
        set({
          openingId: null,
          openError: errorText(e),
        });
      }
    },

    setSelection: (id, sel, anchor) => {
      const patch: Partial<MapDoc> = { sel };
      if (anchor !== undefined) {
        patch.anchor = anchor;
      }
      patchDoc(id, patch);
    },

    selectAll: (id) => {
      const doc = get().docs[id];
      if (doc) {
        patchDoc(id, {
          sel: fullSelection(doc.info.rows, doc.info.cols),
        });
      }
    },

    clearSelection: (id) => {
      const doc = get().docs[id];
      if (doc) {
        patchDoc(id, {
          sel: emptySelection(doc.info.rows, doc.info.cols),
          anchor: null,
        });
      }
    },

    apply: (id, op) => {
      const doc = get().docs[id];
      if (!doc) {
        return;
      }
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
      let changed = false;
      for (let r = 0; r < next.length && !changed; r++) {
        for (let c = 0; c < next[r].length; c++) {
          if (next[r][c] !== doc.raw[r][c]) {
            changed = true;
            break;
          }
        }
      }
      if (!changed) {
        return;
      }
      const undo = [...doc.undo, doc.raw];
      if (undo.length > UNDO_LIMIT) {
        undo.shift();
      }
      patchDoc(id, {
        raw: next,
        undo,
        redo: [],
      });
      schedulePush(id);
    },

    undo: (id) => {
      const doc = get().docs[id];
      if (!doc || doc.undo.length === 0) {
        return;
      }
      const prev = doc.undo[doc.undo.length - 1];
      patchDoc(id, {
        raw: prev,
        undo: doc.undo.slice(0, -1),
        redo: [...doc.redo, doc.raw],
      });
      schedulePush(id);
    },

    redo: (id) => {
      const doc = get().docs[id];
      if (!doc || doc.redo.length === 0) {
        return;
      }
      const next = doc.redo[doc.redo.length - 1];
      patchDoc(id, {
        raw: next,
        redo: doc.redo.slice(0, -1),
        undo: [...doc.undo, doc.raw],
      });
      schedulePush(id);
    },

    pushRam: async (id) => {
      const doc = get().docs[id];
      if (!doc || doc.pushing) {
        return;
      }
      const cells = pendingCells(doc);
      if (cells.length === 0) {
        return;
      }
      patchDoc(id, {
        pushing: true,
        pushError: null,
      });
      try {
        await getBackend().writeCells(id, cells);
        const current = get().docs[id];
        if (!current) {
          return;
        }
        // Only mark the values that were actually sent; the user may have kept
        // editing during the write, those cells stay pending.
        const ram = cloneGrid(current.ram);
        for (const cell of cells) {
          ram[cell.row][cell.col] = cell.raw;
        }
        patchDoc(id, {
          ram,
          pushing: false,
        });
        const after = get().docs[id];
        if (after && pendingCells(after).length > 0) {
          schedulePush(id);
        }
      } catch (e) {
        patchDoc(id, {
          pushing: false,
          pushError: errorText(e),
        });
      }
    },

    syncRam: async () => {
      for (const id of Object.keys(get().docs)) {
        try {
          const data = await getBackend().getMap(id);
          patchDoc(id, {
            ram: cloneGrid(data.raw),
            pushError: null,
          });
        } catch (e) {
          patchDoc(id, {
            pushError: errorText(e),
          });
        }
      }
    },

    resetDocs: () => {
      set({
        docs: {},
        currentId: null,
        list: [],
      });
    },
  };
});
