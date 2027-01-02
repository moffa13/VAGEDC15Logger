import { Emitter, type Backend, type Unsubscribe } from './backend';
import type {
  CellWrite,
  ConnectionSettings,
  ConnectionStatus,
  LiveChannel,
  LiveFrame,
  MapData,
  MapInfo,
} from './types';

// Real backend over a single WebSocket (see PROTOCOL.md).
//   request  : { "id": 12, "method": "getMap", "params": { "id": "smoke_limiter" } }
//   response : { "id": 12, "result": { ... } }   or   { "id": 12, "error": "message" }
//   event    : { "event": "status", "data": { ... } }
//              { "event": "frame",  "data": { "t": 1234, "values": { "rpm": 2100 } } }

interface Pending {
  resolve: (value: unknown) => void;
  reject: (reason: Error) => void;
  timer: ReturnType<typeof setTimeout>;
}

const REQUEST_TIMEOUT_MS = 10000;
const RECONNECT_DELAY_MS = 2000;
// The server cannot read more RAM addresses at once
const MAX_WATCHED = 30;
const RAM_CHANNEL_PREFIX = 'ram_';

function resolveUrl(url: string): string {
  if (url.startsWith('ws://') || url.startsWith('wss://')) {
    return url;
  }
  const proto = location.protocol === 'https:' ? 'wss://' : 'ws://';
  return proto + location.host + (url.startsWith('/') ? url : '/' + url);
}

export class WsBackend implements Backend {
  readonly kind = 'ws' as const;

  private url: string;
  private socket: WebSocket | null = null;
  private running = false;
  private reconnectTimer: ReturnType<typeof setTimeout> | null = null;
  private nextId = 1;
  private pending = new Map<number, Pending>();
  private statusEmitter = new Emitter<ConnectionStatus>();
  private frameEmitter = new Emitter<LiveFrame>();
  private status: ConnectionStatus = {
    state: 'disconnected',
    backendOnline: false,
  };
  // RAM addresses of the opened maps, the most recent ones last
  private watched: number[] = [];

  constructor(url: string) {
    this.url = resolveUrl(url);
  }

  start(): void {
    this.running = true;
    this.open();
  }

  stop(): void {
    this.running = false;
    if (this.reconnectTimer !== null) {
      clearTimeout(this.reconnectTimer);
      this.reconnectTimer = null;
    }
    if (this.socket) {
      this.socket.close();
      this.socket = null;
    }
    this.failAllPending('Backend arrêté');
    this.setStatus({
      state: 'disconnected',
      backendOnline: false,
    });
  }

  listPorts(): Promise<string[]> {
    return this.request<string[]>('listPorts');
  }

  listMaps(): Promise<MapInfo[]> {
    return this.request<MapInfo[]>('listMaps');
  }

  async getMap(id: string): Promise<MapData> {
    const data = await this.request<MapData>('getMap', { id });
    return data;
  }

  async writeCells(id: string, cells: CellWrite[]): Promise<void> {
    await this.request<null>('writeCells', { id, cells });
  }

  listChannels(): Promise<LiveChannel[]> {
    return this.request<LiveChannel[]>('listChannels');
  }

  async connect(settings: ConnectionSettings): Promise<void> {
    await this.request<null>('connect', settings);
  }

  async disconnect(): Promise<void> {
    await this.request<null>('disconnect');
  }

  onStatus(cb: (status: ConnectionStatus) => void): Unsubscribe {
    cb(this.status);
    return this.statusEmitter.on(cb);
  }

  onFrame(cb: (frame: LiveFrame) => void): Unsubscribe {
    return this.frameEmitter.on(cb);
  }

  private open(): void {
    if (!this.running) {
      return;
    }
    let socket: WebSocket;
    try {
      socket = new WebSocket(this.url);
    } catch {
      this.scheduleReconnect();
      return;
    }
    this.socket = socket;

    socket.onopen = () => {
      this.setStatus({
        ...this.status,
        backendOnline: true,
      });
      // The server forgets the addresses when the socket is closed
      this.sendWatched();
    };

    socket.onmessage = (ev) => {
      this.handleMessage(ev.data);
    };

    socket.onclose = () => {
      this.socket = null;
      this.failAllPending('Connexion au backend perdue');
      this.setStatus({
        state: 'disconnected',
        backendOnline: false,
      });
      this.scheduleReconnect();
    };

    socket.onerror = () => {
      // onclose follows and handles the reconnect.
    };
  }

  private scheduleReconnect(): void {
    if (!this.running || this.reconnectTimer !== null) {
      return;
    }
    this.reconnectTimer = setTimeout(
      () => {
        this.reconnectTimer = null;
        this.open();
      },
      RECONNECT_DELAY_MS,
    );
  }

  // Only read the live inputs of the displayed map ("ram_0xC1A2" -> 0xC1A2)
  watchAxes(channels: (string | undefined)[]): void {
    const addresses = channels
      .filter((c): c is string => !!c && c.startsWith(RAM_CHANNEL_PREFIX))
      .map((c) => Number(c.slice(RAM_CHANNEL_PREFIX.length)));

    this.watched = [...new Set(addresses)];
    this.sendWatched();
  }

  private sendWatched(): void {
    this.request<null>('watch', { addresses: this.watched }).catch(console.error);
  }

  private handleMessage(raw: unknown): void {
    if (typeof raw !== 'string') {
      return;
    }
    let msg: {
      id?: number;
      result?: unknown;
      error?: string;
      event?: string;
      data?: unknown;
    };
    try {
      msg = JSON.parse(raw);
    } catch {
      return;
    }

    if (msg.event === 'frame') {
      this.frameEmitter.emit(msg.data as LiveFrame);
      return;
    }
    if (msg.event === 'status') {
      this.setStatus({
        ...(msg.data as ConnectionStatus),
        backendOnline: true,
      });
      return;
    }
    if (typeof msg.id === 'number') {
      const p = this.pending.get(msg.id);
      if (!p) {
        return;
      }
      this.pending.delete(msg.id);
      clearTimeout(p.timer);
      if (msg.error !== undefined) {
        p.reject(new Error(msg.error));
      } else {
        p.resolve(msg.result ?? null);
      }
    }
  }

  private request<T>(method: string, params?: unknown): Promise<T> {
    const socket = this.socket;
    if (!socket || socket.readyState !== WebSocket.OPEN) {
      return Promise.reject(new Error('Backend injoignable'));
    }
    const id = this.nextId++;
    return new Promise<T>((resolve, reject) => {
      const timer = setTimeout(
        () => {
          this.pending.delete(id);
          reject(new Error(`Timeout sur ${method}`));
        },
        REQUEST_TIMEOUT_MS,
      );
      this.pending.set(id, {
        resolve: resolve as (value: unknown) => void,
        reject,
        timer,
      });
      socket.send(JSON.stringify({ id, method, params: params ?? {} }));
    });
  }

  private failAllPending(reason: string): void {
    for (const p of this.pending.values()) {
      clearTimeout(p.timer);
      p.reject(new Error(reason));
    }
    this.pending.clear();
  }

  private setStatus(status: ConnectionStatus): void {
    this.status = status;
    this.statusEmitter.emit(status);
  }
}
