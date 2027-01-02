import { Emitter, type Backend, type Unsubscribe } from './backend';
import { buildMockMaps, MOCK_CHANNELS } from './mockData';
import type {
  CellWrite,
  ConnectionSettings,
  ConnectionStatus,
  LiveChannel,
  LiveFrame,
  MapData,
  MapInfo,
} from './types';
import { gridToPhys } from '../lib/convert';
import { lookup } from '../lib/interp';

const FRAME_HZ = 25;

function delay(ms: number): Promise<void> {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

function approach(current: number, target: number, tau: number, dt: number): number {
  return current + (target - current) * (1 - Math.exp(-dt / tau));
}

// Fake backend: serves the mock map set and simulates a car driving around.
// The simulation reads the maps from the fake ECU "RAM", so live tuning edits
// actually change the simulated injection quantity and boost.
export class MockBackend implements Backend {
  readonly kind = 'mock' as const;

  private infos: MapInfo[];
  private maps: Map<string, MapData>;
  private statusEmitter = new Emitter<ConnectionStatus>();
  private frameEmitter = new Emitter<LiveFrame>();
  private status: ConnectionStatus = {
    state: 'disconnected',
    backendOnline: false,
  };
  private timer: ReturnType<typeof setInterval> | null = null;

  // Simulation state.
  private t0 = 0;
  private rpm = 800;
  private pedal = 0;
  private pedalTarget = 0;
  private nextPedalChange = 0;
  private boost = 1013;
  private coolant = 45;
  private gear = 1;

  constructor() {
    const built = buildMockMaps();
    this.infos = built.infos;
    this.maps = built.data;
  }

  start(): void {
    this.setStatus({
      state: 'disconnected',
      backendOnline: true,
    });
  }

  stop(): void {
    this.stopSimulation();
    this.setStatus({
      state: 'disconnected',
      backendOnline: false,
    });
  }

  async listPorts(): Promise<string[]> {
    await delay(100);
    return ['COM3', 'COM5', '/dev/ttyUSB0'];
  }

  async listMaps(): Promise<MapInfo[]> {
    await delay(150);
    return this.infos.map((info) => ({ ...info }));
  }

  async getMap(id: string): Promise<MapData> {
    await delay(120);
    const map = this.maps.get(id);
    if (!map) {
      throw new Error(`Map inconnue : ${id}`);
    }
    return structuredClone(map);
  }

  async watch(_addresses: number[]): Promise<void> {}

  async writeCells(id: string, cells: CellWrite[]): Promise<void> {
    if (this.status.state !== 'connected') {
      throw new Error('Calculateur non connecté');
    }
    const map = this.maps.get(id);
    if (!map) {
      throw new Error(`Map inconnue : ${id}`);
    }
    // Roughly mimic a slow K-line RAM write.
    await delay(Math.min(400, 20 + cells.length * 4));
    for (const cell of cells) {
      map.raw[cell.row][cell.col] = cell.raw;
    }
  }

  async listChannels(): Promise<LiveChannel[]> {
    await delay(50);
    return MOCK_CHANNELS.map((c) => ({ ...c }));
  }

  async connect(settings: ConnectionSettings): Promise<void> {
    if (this.status.state === 'connected' || this.status.state === 'connecting') {
      return;
    }
    this.setStatus({
      state: 'connecting',
      backendOnline: true,
      protocol: settings.protocol,
      port: settings.port,
    });
    await delay(1200);
    if (!settings.port) {
      this.setStatus({
        state: 'error',
        backendOnline: true,
        protocol: settings.protocol,
        error: 'Aucun port sélectionné',
      });
      return;
    }
    this.setStatus({
      state: 'connected',
      backendOnline: true,
      protocol: settings.protocol,
      port: settings.port,
      sampleRate: FRAME_HZ,
      ecu: {
        partNumber: '038906019FR',
        softwareVersion: '1039S02900 1166',
        hardwareNumber: '0281010302',
        description: '1,9l R4 EDC  G000SG  (simulé)',
      },
    });
    this.startSimulation();
  }

  async disconnect(): Promise<void> {
    this.stopSimulation();
    await delay(200);
    this.setStatus({
      state: 'disconnected',
      backendOnline: true,
    });
  }

  onStatus(cb: (status: ConnectionStatus) => void): Unsubscribe {
    cb(this.status);
    return this.statusEmitter.on(cb);
  }

  onFrame(cb: (frame: LiveFrame) => void): Unsubscribe {
    return this.frameEmitter.on(cb);
  }

  private setStatus(status: ConnectionStatus): void {
    this.status = status;
    this.statusEmitter.emit(status);
  }

  private startSimulation(): void {
    this.stopSimulation();
    this.t0 = performance.now();
    this.nextPedalChange = 0;
    this.timer = setInterval(
      () => this.tick(),
      1000 / FRAME_HZ,
    );
  }

  private stopSimulation(): void {
    if (this.timer !== null) {
      clearInterval(this.timer);
      this.timer = null;
    }
  }

  // Physical lookup in a map currently stored in fake RAM.
  private mapLookup(id: string, x: number, y: number): number {
    const data = this.maps.get(id);
    const info = this.infos.find((i) => i.id === id);
    if (!data || !info) {
      return 0;
    }
    const phys = gridToPhys(info, data.raw);
    return lookup(data.x.values, data.y.values, phys, x, y);
  }

  private tick(): void {
    const dt = 1 / FRAME_HZ;
    const t = performance.now() - this.t0;

    // Driver: pick a new pedal target every few seconds.
    if (t >= this.nextPedalChange) {
      const r = Math.random();
      if (r < 0.2) {
        this.pedalTarget = 0;
      } else if (r < 0.55) {
        this.pedalTarget = 100;
      } else {
        this.pedalTarget = 20 + Math.random() * 60;
      }
      this.nextPedalChange = t + 1500 + Math.random() * 3000;
    }
    this.pedal = approach(this.pedal, this.pedalTarget, 0.25, dt);

    const atm = 1005;
    const maf = this.boost * 0.465;
    const wish = this.mapLookup('driver_wish', this.rpm, this.pedal);
    const smoke = this.mapLookup('smoke_limiter', maf, this.rpm);
    const torque = this.mapLookup('torque_limiter', this.rpm, atm);
    const iq = Math.max(0, Math.min(wish, smoke, torque));

    // Engine speed: torque accelerates, drag and gear ratio slow it down.
    const gearFactor = [0, 1.0, 0.62, 0.42, 0.31, 0.25][this.gear];
    const accel = (iq * 95 - 300 - this.rpm * 0.08) * gearFactor;
    this.rpm += accel * dt;
    if (this.rpm > 4300 && this.gear < 5) {
      this.gear++;
      this.rpm = 2500;
    }
    if (this.rpm < 1300 && this.gear > 1) {
      this.gear--;
      this.rpm = 2100;
    }
    if (this.rpm < 800) {
      this.rpm = 800;
    }

    // Turbo: target from maps, spool limited at low rpm, first-order lag.
    const target = Math.min(
      this.mapLookup('boost_target', iq, this.rpm),
      this.mapLookup('boost_limit_map', this.rpm, atm),
      this.mapLookup('boost_limiter', 0, 0),
    );
    const spoolMax = 1013 + Math.max(0, this.rpm - 1100) * 0.9;
    this.boost = approach(this.boost, Math.min(target, spoolMax), 0.6, dt);

    this.coolant = approach(this.coolant, 89, 60, dt);

    const values: Record<string, number> = {
      rpm: this.rpm,
      pedal: this.pedal,
      iq,
      maf,
      boost: this.boost + (Math.random() - 0.5) * 15,
      boostSp: target,
      n75: this.mapLookup('n75_duty', iq, this.rpm),
      soi: this.mapLookup('soi', iq, this.rpm),
      atm,
      coolant: this.coolant,
      speed: this.rpm / 1000 * [0, 8, 14, 21, 29, 37][this.gear],
    };
    this.frameEmitter.emit({ t, values });
  }
}
