import { create } from 'zustand';
import type { ConnectionStatus, LiveChannel, LiveFrame } from '../api/types';
import { frameBuffer } from './frameBuffer';
import { useSettings } from './settingsStore';

export type FrameSource = 'live' | 'replay';

export interface ReplayState {
  name: string;
  frames: LiveFrame[];
  index: number;
  playing: boolean;
  speed: number;
}

interface LiveStore {
  status: ConnectionStatus;
  channels: LiveChannel[];
  latest: LiveFrame | null;
  // Last N frames, used for the live pointer trail.
  recent: LiveFrame[];
  source: FrameSource;
  recording: boolean;
  recordedCount: number;
  replay: ReplayState | null;

  setStatus: (status: ConnectionStatus) => void;
  setChannels: (channels: LiveChannel[]) => void;
  ingest: (frame: LiveFrame, origin: FrameSource) => void;
  clearLive: () => void;

  startRecording: () => void;
  stopRecording: () => void;
  clearRecording: () => void;

  loadReplay: (name: string, frames: LiveFrame[]) => void;
  closeReplay: () => void;
  playReplay: () => void;
  pauseReplay: () => void;
  seekReplay: (index: number) => void;
  setReplaySpeed: (speed: number) => void;
}

let replayTimer: ReturnType<typeof setInterval> | null = null;
let replayWallStart = 0;
let replayTimeStart = 0;

function stopReplayTimer(): void {
  if (replayTimer !== null) {
    clearInterval(replayTimer);
    replayTimer = null;
  }
}

export const useLive = create<LiveStore>((set, get) => ({
  status: {
    state: 'disconnected',
    backendOnline: false,
  },
  channels: [],
  latest: null,
  recent: [],
  source: 'live',
  recording: false,
  recordedCount: 0,
  replay: null,

  setStatus: (status) => set({ status }),

  setChannels: (channels) => set({ channels }),

  ingest: (frame, origin) => {
    const state = get();
    // While a replay is loaded, live frames are still recorded but do not drive the UI.
    if (origin === 'live' && state.recording) {
      frameBuffer.recorded.push(frame);
    }
    if (origin === 'live' && state.replay) {
      if (state.recording) {
        set({ recordedCount: frameBuffer.recorded.length });
      }
      return;
    }
    frameBuffer.pushHistory(frame);
    const trail = useSettings.getState().settings.trailLength;
    const recent = state.recent.length >= trail
      ? state.recent.slice(state.recent.length - trail + 1)
      : state.recent.slice();
    recent.push(frame);
    set({
      latest: frame,
      recent,
      source: origin,
      recordedCount: frameBuffer.recorded.length,
    });
  },

  clearLive: () => {
    frameBuffer.resetHistory();
    set({
      latest: null,
      recent: [],
    });
  },

  startRecording: () => {
    frameBuffer.recorded = [];
    set({
      recording: true,
      recordedCount: 0,
    });
  },

  stopRecording: () => set({ recording: false }),

  clearRecording: () => {
    frameBuffer.recorded = [];
    set({ recordedCount: 0 });
  },

  loadReplay: (name, frames) => {
    stopReplayTimer();
    frameBuffer.resetHistory();
    set({
      replay: {
        name,
        frames,
        index: 0,
        playing: false,
        speed: 1,
      },
      latest: null,
      recent: [],
      source: 'replay',
    });
    get().seekReplay(0);
  },

  closeReplay: () => {
    stopReplayTimer();
    frameBuffer.resetHistory();
    set({
      replay: null,
      latest: null,
      recent: [],
      source: 'live',
    });
  },

  playReplay: () => {
    const replay = get().replay;
    if (!replay || replay.frames.length === 0) {
      return;
    }
    stopReplayTimer();
    let index = replay.index;
    if (index >= replay.frames.length - 1) {
      get().seekReplay(0);
      index = 0;
    }
    replayWallStart = performance.now();
    replayTimeStart = replay.frames[index].t;
    set({
      replay: {
        ...replay,
        index,
        playing: true,
      },
    });

    replayTimer = setInterval(
      () => {
        const r = get().replay;
        if (!r || !r.playing) {
          stopReplayTimer();
          return;
        }
        const virtualT = replayTimeStart + (performance.now() - replayWallStart) * r.speed;
        let i = r.index;
        while (i + 1 < r.frames.length && r.frames[i + 1].t <= virtualT) {
          i++;
          get().ingest(r.frames[i], 'replay');
        }
        const done = i >= r.frames.length - 1;
        set({
          replay: {
            ...r,
            index: i,
            playing: !done,
          },
        });
        if (done) {
          stopReplayTimer();
        }
      },
      20,
    );
  },

  pauseReplay: () => {
    stopReplayTimer();
    const replay = get().replay;
    if (replay) {
      set({
        replay: {
          ...replay,
          playing: false,
        },
      });
    }
  },

  seekReplay: (index) => {
    const replay = get().replay;
    if (!replay || replay.frames.length === 0) {
      return;
    }
    const i = Math.max(0, Math.min(replay.frames.length - 1, index));
    const frame = replay.frames[i];
    const trail = useSettings.getState().settings.trailLength;
    // Rebuild the chart history so the window ending at the seek point is visible.
    const windowMs = useSettings.getState().settings.chartWindowSec * 1000;
    let start = i;
    while (start > 0 && frame.t - replay.frames[start - 1].t <= windowMs) {
      start--;
    }
    frameBuffer.resetHistory(replay.frames.slice(start, i + 1));
    replayWallStart = performance.now();
    replayTimeStart = frame.t;
    set({
      replay: {
        ...replay,
        index: i,
      },
      latest: frame,
      recent: replay.frames.slice(Math.max(0, i - trail + 1), i + 1),
      source: 'replay',
    });
  },

  setReplaySpeed: (speed) => {
    const replay = get().replay;
    if (!replay) {
      return;
    }
    // Re-anchor the clock so the playback does not jump when the speed changes.
    replayWallStart = performance.now();
    replayTimeStart = replay.frames[replay.index]?.t ?? 0;
    set({
      replay: {
        ...replay,
        speed,
      },
    });
  },
}));
