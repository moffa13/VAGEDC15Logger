import { create } from 'zustand';
import type { ConnectionSettings } from '../api/types';

export type BackendKind = 'mock' | 'ws';

export interface Settings {
  backendKind: BackendKind;
  wsUrl: string;
  connection: ConnectionSettings;
  // Push every edit to ECU RAM immediately when connected.
  autoPushRam: boolean;
  smoothStrength: number;
  smoothPasses: number;
  // Number of past live samples drawn behind the live pointer.
  trailLength: number;
  // Visible time window of the log charts, in seconds.
  chartWindowSec: number;
  // Edits changing a cell by more than this percentage ask for confirmation (0 = off).
  confirmAbovePct: number;
}

const STORAGE_KEY = 'edc15-tuner.settings';

const DEFAULTS: Settings = {
  backendKind: 'mock',
  wsUrl: '/ws',
  connection: {
    protocol: 'KWP2000',
    port: 'COM3',
    baudrate: 10400,
    autoReconnect: true,
  },
  autoPushRam: true,
  smoothStrength: 0.5,
  smoothPasses: 1,
  trailLength: 40,
  chartWindowSec: 20,
  confirmAbovePct: 25,
};

function load(): Settings {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) {
      return DEFAULTS;
    }
    const parsed = JSON.parse(raw) as Partial<Settings>;
    return {
      ...DEFAULTS,
      ...parsed,
      connection: {
        ...DEFAULTS.connection,
        ...(parsed.connection ?? {}),
      },
    };
  } catch {
    return DEFAULTS;
  }
}

function save(settings: Settings): void {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(settings));
  } catch {
    // Storage unavailable (private mode, sandbox): settings stay in memory only.
  }
}

interface SettingsStore {
  settings: Settings;
  update: (patch: Partial<Settings>) => void;
  updateConnection: (patch: Partial<ConnectionSettings>) => void;
  reset: () => void;
}

export const useSettings = create<SettingsStore>((set, get) => ({
  settings: load(),
  update: (patch) => {
    const settings = {
      ...get().settings,
      ...patch,
    };
    save(settings);
    set({ settings });
  },
  updateConnection: (patch) => {
    const settings = {
      ...get().settings,
      connection: {
        ...get().settings.connection,
        ...patch,
      },
    };
    save(settings);
    set({ settings });
  },
  reset: () => {
    save(DEFAULTS);
    set({ settings: DEFAULTS });
  },
}));
