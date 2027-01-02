import type {
  CellWrite,
  ConnectionSettings,
  ConnectionStatus,
  LiveChannel,
  LiveFrame,
  MapData,
  MapInfo,
} from './types';

export type Unsubscribe = () => void;

// Everything the UI needs from the backend.
// MockBackend fakes it, WsBackend talks to the real C++ process.
export interface Backend {
  readonly kind: 'mock' | 'ws';

  // Opens the link to the backend process itself (not the ECU).
  start(): void;
  stop(): void;

  listPorts(): Promise<string[]>;
  listMaps(): Promise<MapInfo[]>;
  getMap(id: string): Promise<MapData>;
  // Live tuning: write raw cell values into ECU RAM.
  writeCells(id: string, cells: CellWrite[]): Promise<void>;
  listChannels(): Promise<LiveChannel[]>;

  connect(settings: ConnectionSettings): Promise<void>;
  disconnect(): Promise<void>;

  onStatus(cb: (status: ConnectionStatus) => void): Unsubscribe;
  onFrame(cb: (frame: LiveFrame) => void): Unsubscribe;
}

// Tiny typed event emitter used by both implementations.
export class Emitter<T> {
  private listeners = new Set<(value: T) => void>();

  on(cb: (value: T) => void): Unsubscribe {
    this.listeners.add(cb);
    return () => {
      this.listeners.delete(cb);
    };
  }

  emit(value: T): void {
    for (const cb of this.listeners) {
      cb(value);
    }
  }
}
