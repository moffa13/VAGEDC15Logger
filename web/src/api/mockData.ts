import type { Axis, LiveChannel, MapData, MapInfo } from './types';
import { toRaw } from '../lib/convert';

// Fake but plausible EDC15 (VAG 1.9 TDI) map set used until the C++ backend exists.

interface MapDef {
  info: MapInfo;
  x: Axis;
  y: Axis;
  // Physical value generator: (x value, y value) -> physical value.
  fn: (x: number, y: number) => number;
}

const RPM_16 = [
  750, 1000, 1250, 1500, 1750, 2000, 2250, 2500,
  2750, 3000, 3250, 3500, 3750, 4000, 4250, 4500,
];

const IQ_10 = [0, 5, 10, 15, 20, 25, 30, 35, 40, 50];

const PEDAL_10 = [0, 10, 20, 30, 40, 50, 60, 70, 85, 100];

const MAF_16 = [
  150, 200, 250, 300, 350, 400, 450, 500,
  550, 600, 650, 700, 750, 800, 900, 1000,
];

const ATM_3 = [800, 900, 1013];

const RPM_20 = [
  750, 1000, 1250, 1500, 1750, 2000, 2250, 2500, 2750, 3000,
  3250, 3500, 3750, 4000, 4250, 4500, 4750, 5000, 5250, 5500,
];

function clamp(v: number, lo: number, hi: number): number {
  return Math.max(lo, Math.min(hi, v));
}

function smoothstep(e0: number, e1: number, x: number): number {
  const t = clamp((x - e0) / (e1 - e0), 0, 1);
  return t * t * (3 - 2 * t);
}

// Torque-like curve used by several maps: rises to a plateau then falls.
function torqueShape(rpm: number): number {
  const rise = smoothstep(750, 1900, rpm);
  const fall = 1 - 0.45 * smoothstep(2600, 4600, rpm);
  return 0.35 + 0.65 * rise * fall;
}

const DEFS: MapDef[] = [
  {
    info: {
      id: 'driver_wish',
      name: 'Driver wish',
      category: 'Injection',
      description: 'Demande conducteur : débit en fonction de la pédale et du régime',
      address: 0x5a1c2,
      rows: 10,
      cols: 16,
      dataType: 'u16',
      factor: 0.01,
      offset: 0,
      unit: 'mg/stk',
      decimals: 2,
      min: 0,
      max: 90,
    },
    x: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    y: { name: 'Pédale', unit: '%', values: PEDAL_10, channel: 'pedal' },
    fn: (rpm, pedal) => {
      const p = pedal / 100;
      return clamp(p * 58 * (0.75 + 0.25 * torqueShape(rpm)) + (1 - p) * 4 - rpm * 0.0004, 0, 70);
    },
  },
  {
    info: {
      id: 'smoke_limiter',
      name: 'Smoke limiter',
      category: 'Limiteurs',
      description: 'Limiteur de fumée : débit max en fonction de la masse d\'air',
      address: 0x5a3e0,
      rows: 16,
      cols: 16,
      dataType: 'u16',
      factor: 0.01,
      offset: 0,
      unit: 'mg/stk',
      decimals: 2,
      min: 0,
      max: 90,
    },
    x: { name: 'Masse d\'air', unit: 'mg/stk', values: MAF_16, channel: 'maf' },
    y: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    fn: (maf, rpm) => {
      const lambda = 1.32 - 0.06 * smoothstep(1500, 3500, rpm);
      return clamp(maf / (14.5 * lambda), 0, 70);
    },
  },
  {
    info: {
      id: 'torque_limiter',
      name: 'Torque limiter',
      category: 'Limiteurs',
      description: 'Limiteur de couple : débit max selon régime et pression atmosphérique',
      address: 0x5a8a4,
      rows: 3,
      cols: 20,
      dataType: 'u16',
      factor: 0.01,
      offset: 0,
      unit: 'mg/stk',
      decimals: 2,
      min: 0,
      max: 90,
    },
    x: { name: 'Régime', unit: 'rpm', values: RPM_20, channel: 'rpm' },
    y: { name: 'Pression atm.', unit: 'mbar', values: ATM_3, channel: 'atm' },
    fn: (rpm, atm) => {
      const cut = rpm > 4750 ? 1 - smoothstep(4750, 5250, rpm) : 1;
      return clamp(48 * torqueShape(rpm) * (0.85 + 0.15 * (atm - 800) / 213) * cut, 0, 70);
    },
  },
  {
    info: {
      id: 'boost_target',
      name: 'Boost target',
      category: 'Turbo',
      description: 'Consigne de pression de suralimentation (absolue)',
      address: 0x5b0f6,
      rows: 16,
      cols: 10,
      dataType: 'u16',
      factor: 1,
      offset: 0,
      unit: 'mbar',
      decimals: 0,
      min: 900,
      max: 3000,
    },
    x: { name: 'Débit', unit: 'mg/stk', values: IQ_10, channel: 'iq' },
    y: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    fn: (iq, rpm) => {
      const load = smoothstep(5, 40, iq);
      const spool = smoothstep(1000, 2000, rpm);
      const taper = 1 - 0.25 * smoothstep(3000, 4500, rpm);
      return Math.round(1013 + 1200 * load * spool * taper);
    },
  },
  {
    info: {
      id: 'boost_limiter',
      name: 'Boost limiter (SVBL)',
      category: 'Turbo',
      description: 'Limite absolue de pression de suralimentation',
      address: 0x5b3a8,
      rows: 1,
      cols: 1,
      dataType: 'u16',
      factor: 1,
      offset: 0,
      unit: 'mbar',
      decimals: 0,
      min: 1000,
      max: 3500,
    },
    x: { name: '-', unit: '', values: [0] },
    y: { name: '-', unit: '', values: [0] },
    fn: () => 2450,
  },
  {
    info: {
      id: 'boost_limit_map',
      name: 'Boost limit map',
      category: 'Turbo',
      description: 'Limitation de pression selon régime et pression atmosphérique',
      address: 0x5b1e4,
      rows: 3,
      cols: 16,
      dataType: 'u16',
      factor: 1,
      offset: 0,
      unit: 'mbar',
      decimals: 0,
      min: 900,
      max: 3500,
    },
    x: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    y: { name: 'Pression atm.', unit: 'mbar', values: ATM_3, channel: 'atm' },
    fn: (rpm, atm) => Math.round(2350 - 150 * smoothstep(3000, 4500, rpm) - (1013 - atm) * 0.6),
  },
  {
    info: {
      id: 'n75_duty',
      name: 'N75 duty cycle',
      category: 'Turbo',
      description: 'Rapport cyclique de pilotage de l\'électrovanne N75',
      address: 0x5b52c,
      rows: 16,
      cols: 10,
      dataType: 'u16',
      factor: 0.01,
      offset: 0,
      unit: '%',
      decimals: 1,
      min: 0,
      max: 100,
    },
    x: { name: 'Débit', unit: 'mg/stk', values: IQ_10, channel: 'iq' },
    y: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    fn: (iq, rpm) => {
      const duty = 30 + 50 * smoothstep(5, 35, iq) * (1 - 0.3 * smoothstep(2500, 4500, rpm));
      return clamp(duty, 0, 95);
    },
  },
  {
    info: {
      id: 'soi',
      name: 'Start of injection',
      category: 'Calage',
      description: 'Début d\'injection (avance)',
      address: 0x5c2a0,
      rows: 16,
      cols: 10,
      dataType: 'u16',
      factor: 0.0234375,
      offset: -78,
      unit: '°BTDC',
      decimals: 2,
      min: -10,
      max: 30,
    },
    x: { name: 'Débit', unit: 'mg/stk', values: IQ_10, channel: 'iq' },
    y: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    fn: (iq, rpm) => 1.5 + 14 * smoothstep(800, 4200, rpm) - 3 * smoothstep(10, 45, iq),
  },
  {
    info: {
      id: 'duration',
      name: 'Injection duration',
      category: 'Calage',
      description: 'Durée d\'injection en degrés vilebrequin',
      address: 0x5c6f8,
      rows: 16,
      cols: 10,
      dataType: 'u16',
      factor: 0.0234375,
      offset: 0,
      unit: '°CA',
      decimals: 2,
      min: 0,
      max: 40,
    },
    x: { name: 'Débit', unit: 'mg/stk', values: IQ_10, channel: 'iq' },
    y: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    fn: (iq, rpm) => 2 + iq * 0.42 * (0.8 + 0.4 * smoothstep(1000, 4500, rpm)),
  },
  {
    info: {
      id: 'egr',
      name: 'EGR / MAF target',
      category: 'EGR',
      description: 'Consigne de masse d\'air (pilotage EGR)',
      address: 0x5d0c2,
      rows: 16,
      cols: 10,
      dataType: 'u16',
      factor: 0.1,
      offset: 0,
      unit: 'mg/stk',
      decimals: 1,
      min: 0,
      max: 1200,
    },
    x: { name: 'Débit', unit: 'mg/stk', values: IQ_10, channel: 'iq' },
    y: { name: 'Régime', unit: 'rpm', values: RPM_16, channel: 'rpm' },
    fn: (iq, rpm) => 280 + iq * 11 + 60 * smoothstep(1000, 3000, rpm),
  },
  {
    info: {
      id: 'rev_limiter',
      name: 'Rev limiter',
      category: 'Divers',
      description: 'Coupure d\'injection en fonction du débit',
      address: 0x5d4a0,
      rows: 1,
      cols: 10,
      dataType: 'u16',
      factor: 1,
      offset: 0,
      unit: 'rpm',
      decimals: 0,
      min: 3000,
      max: 6000,
    },
    x: { name: 'Débit', unit: 'mg/stk', values: IQ_10, channel: 'iq' },
    y: { name: '-', unit: '', values: [0] },
    fn: (iq) => Math.round(5200 - iq * 8),
  },
];

export function buildMockMaps(): { infos: MapInfo[]; data: Map<string, MapData> } {
  const infos: MapInfo[] = [];
  const data = new Map<string, MapData>();
  for (const def of DEFS) {
    const grid: number[][] = [];
    for (let r = 0; r < def.info.rows; r++) {
      const row: number[] = [];
      for (let c = 0; c < def.info.cols; c++) {
        const phys = def.fn(def.x.values[c], def.y.values[r]);
        row.push(toRaw(def.info, phys));
      }
      grid.push(row);
    }
    infos.push(def.info);
    data.set(def.info.id, {
      id: def.info.id,
      x: def.x,
      y: def.y,
      raw: grid.map((row) => row.slice()),
      original: grid.map((row) => row.slice()),
    });
  }
  return { infos, data };
}

export const MOCK_CHANNELS: LiveChannel[] = [
  { id: 'rpm', name: 'Régime', unit: 'rpm', min: 0, max: 5000, decimals: 0 },
  { id: 'pedal', name: 'Pédale', unit: '%', min: 0, max: 100, decimals: 1 },
  { id: 'iq', name: 'Débit injecté', unit: 'mg/stk', min: 0, max: 70, decimals: 2 },
  { id: 'maf', name: 'Masse d\'air', unit: 'mg/stk', min: 0, max: 1200, decimals: 0 },
  { id: 'boost', name: 'Pression turbo', unit: 'mbar', min: 900, max: 2800, decimals: 0 },
  { id: 'boostSp', name: 'Consigne turbo', unit: 'mbar', min: 900, max: 2800, decimals: 0 },
  { id: 'n75', name: 'N75', unit: '%', min: 0, max: 100, decimals: 1 },
  { id: 'soi', name: 'Avance', unit: '°BTDC', min: -5, max: 25, decimals: 2 },
  { id: 'atm', name: 'Pression atm.', unit: 'mbar', min: 800, max: 1050, decimals: 0 },
  { id: 'coolant', name: 'T° eau', unit: '°C', min: -20, max: 120, decimals: 1 },
  { id: 'speed', name: 'Vitesse', unit: 'km/h', min: 0, max: 220, decimals: 0 },
];
