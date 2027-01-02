// Shared types between the frontend and the backend.
// These shapes are mirrored 1:1 by the JSON protocol described in PROTOCOL.md.

export type DataType = 'u8' | 's8' | 'u16' | 's16';

export interface Axis {
  name: string;
  unit: string;
  // Physical values, strictly increasing.
  values: number[];
  // Live channel id used to place the live pointer on this axis (optional).
  channel?: string;
}

export interface MapInfo {
  id: string;
  name: string;
  category: string;
  description?: string;
  address: number;
  rows: number;
  cols: number;
  dataType: DataType;
  // physical = raw * factor + offset
  factor: number;
  offset: number;
  unit: string;
  decimals: number;
  // Optional physical bounds used as safety limits when editing.
  min?: number;
  max?: number;
  xRamAddr?: number;
  yRamAddr?: number;
}

export interface MapData {
  id: string;
  x: Axis;
  y: Axis;
  // Raw values currently in the ECU (RAM when live tuning), rows x cols.
  raw: number[][];
  // Reference values (flash / original file), rows x cols.
  original: number[][];
}

export interface CellWrite {
  row: number;
  col: number;
  raw: number;
}

export interface LiveChannel {
  id: string;
  name: string;
  unit: string;
  min: number;
  max: number;
  decimals: number;
}

export interface LiveFrame {
  // Milliseconds, monotonic.
  t: number;
  values: Record<string, number>;
}

export type Protocol = 'KWP1281' | 'KWP2000';

export type ConnectionState = 'disconnected' | 'connecting' | 'connected' | 'error';

export interface EcuInfo {
  partNumber: string;
  softwareVersion: string;
  hardwareNumber?: string;
  description?: string;
}

export interface ConnectionSettings {
  protocol: Protocol;
  port: string;
  baudrate: number;
  autoReconnect: boolean;
}

export interface ConnectionStatus {
  state: ConnectionState;
  // Backend link (WebSocket) is up; false means the C++ backend itself is unreachable.
  backendOnline: boolean;
  protocol?: Protocol;
  port?: string;
  ecu?: EcuInfo;
  // Measured live frame rate (Hz).
  sampleRate?: number;
  error?: string;
}
