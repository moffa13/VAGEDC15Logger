import type { Backend, Unsubscribe } from '../api/backend';
import { MockBackend } from '../api/mockBackend';
import { WsBackend } from '../api/wsBackend';
import type { ConnectionStatus } from '../api/types';
import { useLive } from '../store/liveStore';
import { useMaps } from '../store/mapStore';
import { useSettings, type BackendKind } from '../store/settingsStore';

// Owns the single backend instance and wires its events into the stores.

let backend: Backend = new MockBackend();
let subscriptions: Unsubscribe[] = [];
let wantConnected = false;
let reconnectTimer: ReturnType<typeof setTimeout> | null = null;
let previousState: ConnectionStatus['state'] = 'disconnected';
let wasOnline = false;

const RECONNECT_DELAY_MS = 3000;

export function getBackend(): Backend {
  return backend;
}

function clearReconnect(): void {
  if (reconnectTimer !== null) {
    clearTimeout(reconnectTimer);
    reconnectTimer = null;
  }
}

function handleStatus(status: ConnectionStatus): void {
  useLive.getState().setStatus(status);

  // Backend just came online: (re)load what the UI needs.
  if (status.backendOnline && !wasOnline) {
    void refreshCatalog();
  }
  wasOnline = status.backendOnline;

  // Fresh ECU link: RAM content is unknown, read it back so pending cells are accurate.
  if (status.state === 'connected' && previousState !== 'connected') {
    void useMaps.getState().syncRam();
  }

  // Unexpected loss of the ECU link: retry if the user asked for a connection.
  const lost =
    (status.state === 'error' || status.state === 'disconnected') &&
    (previousState === 'connected' || previousState === 'connecting');
  previousState = status.state;
  if (lost && wantConnected && useSettings.getState().settings.connection.autoReconnect) {
    clearReconnect();
    reconnectTimer = setTimeout(
      () => {
        reconnectTimer = null;
        if (wantConnected) {
          void connectEcu();
        }
      },
      RECONNECT_DELAY_MS,
    );
  }
}

async function refreshCatalog(): Promise<void> {
  try {
    const channels = await backend.listChannels();
    useLive.getState().setChannels(channels);
  } catch {
    useLive.getState().setChannels([]);
  }
  await useMaps.getState().loadList();
}

export function initBackend(kind: BackendKind, wsUrl: string): void {
  for (const unsub of subscriptions) {
    unsub();
  }
  subscriptions = [];
  clearReconnect();
  wantConnected = false;
  backend.stop();

  useMaps.getState().resetDocs();
  useLive.getState().clearLive();
  useLive.getState().setChannels([]);
  wasOnline = false;
  previousState = 'disconnected';

  backend = kind === 'mock' ? new MockBackend() : new WsBackend(wsUrl);
  subscriptions.push(backend.onStatus(handleStatus));
  subscriptions.push(
    backend.onFrame((frame) => {
      useLive.getState().ingest(frame, 'live');
    }),
  );
  backend.start();
}

export async function connectEcu(): Promise<void> {
  wantConnected = true;
  clearReconnect();
  try {
    await backend.connect(useSettings.getState().settings.connection);
  } catch (e) {
    useLive.getState().setStatus({
      ...useLive.getState().status,
      state: 'error',
      error: e instanceof Error ? e.message : String(e),
    });
  }
}

export async function disconnectEcu(): Promise<void> {
  wantConnected = false;
  clearReconnect();
  try {
    await backend.disconnect();
  } catch {
    // Already gone.
  }
}

export function cancelReconnect(): void {
  wantConnected = false;
  clearReconnect();
}
