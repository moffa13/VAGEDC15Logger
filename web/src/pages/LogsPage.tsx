import { useMemo, useRef, useState } from 'react';
import { useLive } from '../store/liveStore';
import { useSettings } from '../store/settingsStore';
import { csvToFrames, frameBuffer, framesToCsv } from '../store/frameBuffer';
import { SERIES_COLORS } from '../lib/colors';
import { ChannelChart } from '../components/logs/ChannelChart';
import type { LiveChannel } from '../api/types';

const DEFAULT_CHANNELS = ['rpm', 'iq', 'boost', 'boostSp', 'maf'];

function formatDuration(ms: number): string {
  const s = Math.max(0, Math.floor(ms / 1000));
  const m = Math.floor(s / 60);
  const rest = s % 60;
  return `${m}:${String(rest).padStart(2, '0')}`;
}

function timestampName(): string {
  const d = new Date();
  const p = (n: number) => String(n).padStart(2, '0');
  const date = `${d.getFullYear()}${p(d.getMonth() + 1)}${p(d.getDate())}`;
  const time = `${p(d.getHours())}${p(d.getMinutes())}${p(d.getSeconds())}`;
  return `log_${date}_${time}.csv`;
}

function download(name: string, text: string): void {
  const blob = new Blob([text], { type: 'text/csv' });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = name;
  a.click();
  URL.revokeObjectURL(url);
}

// Channels not announced by the backend (e.g. from an imported CSV) get a generic definition.
function channelFor(id: string, known: LiveChannel[]): LiveChannel {
  return (
    known.find((c) => c.id === id) ?? {
      id,
      name: id,
      unit: '',
      min: 0,
      max: 100,
      decimals: 2,
    }
  );
}

export function LogsPage() {
  const channels = useLive((s) => s.channels);
  const latest = useLive((s) => s.latest);
  const status = useLive((s) => s.status);
  const recording = useLive((s) => s.recording);
  const recordedCount = useLive((s) => s.recordedCount);
  const replay = useLive((s) => s.replay);
  const live = useLive.getState();
  const windowSec = useSettings((s) => s.settings.chartWindowSec);
  const update = useSettings((s) => s.update);
  const fileRef = useRef<HTMLInputElement | null>(null);
  const [selected, setSelected] = useState<string[]>(DEFAULT_CHANNELS);

  // Channels available = announced by the backend, plus any found in a loaded replay.
  const allChannels = useMemo(() => {
    const list = channels.slice();
    if (replay && replay.frames.length > 0) {
      for (const key of Object.keys(replay.frames[0].values)) {
        if (!list.some((c) => c.id === key)) {
          list.push(channelFor(key, channels));
        }
      }
    }
    return list;
  }, [channels, replay]);

  const toggle = (id: string) => {
    setSelected(selected.includes(id) ? selected.filter((x) => x !== id) : [...selected, id]);
  };

  const colorOf = (id: string) => {
    const idx = allChannels.findIndex((c) => c.id === id);
    return SERIES_COLORS[Math.max(0, idx) % SERIES_COLORS.length];
  };

  const recorded = frameBuffer.recorded;
  const recordedMs = recorded.length > 1 ? recorded[recorded.length - 1].t - recorded[0].t : 0;

  const onExport = () => {
    if (recorded.length === 0) {
      return;
    }
    const ids = allChannels.map((c) => c.id);
    download(timestampName(), framesToCsv(recorded, ids));
  };

  const onImport = async (file: File) => {
    const text = await file.text();
    const frames = csvToFrames(text);
    if (frames.length === 0) {
      window.alert('Fichier CSV vide ou illisible (attendu : en-tête t_ms;canal1;canal2…)');
      return;
    }
    live.loadReplay(file.name, frames);
  };

  const replayDuration = replay && replay.frames.length > 1
    ? replay.frames[replay.frames.length - 1].t - replay.frames[0].t
    : 0;
  const replayPos = replay && replay.frames.length > 0
    ? replay.frames[replay.index].t - replay.frames[0].t
    : 0;

  const visible = allChannels.filter((c) => selected.includes(c.id));
  const noData = !latest && !replay;

  return (
    <div className="logs-page">
      <aside className="logs-side">
        <h4>Canaux</h4>
        {allChannels.length === 0 && <div className="empty-hint">Aucun canal</div>}
        {allChannels.map((c) => (
          <label key={c.id} className="chan">
            <input
              type="checkbox"
              checked={selected.includes(c.id)}
              onChange={() => toggle(c.id)}
            />
            <span className="swatch" style={{ background: colorOf(c.id) }} />
            <span>{c.name}</span>
            <span className="val">
              {latest?.values[c.id] !== undefined ? latest.values[c.id].toFixed(c.decimals) : '—'}
            </span>
          </label>
        ))}
      </aside>

      <section className="logs-main">
        <div className="logs-toolbar">
          {!replay && (
            <div className={'tool-group' + (recording ? ' recording' : '')}>
              {recording ? (
                <button className="danger" onClick={() => live.stopRecording()}>
                  <span className="rec-dot" />
                  Stop
                </button>
              ) : (
                <button
                  disabled={status.state !== 'connected'}
                  onClick={() => live.startRecording()}
                  title="Enregistrer les données live"
                >
                  <span className="rec-dot" />
                  Enregistrer
                </button>
              )}
              <span className="tag">
                {recordedCount} pts · {formatDuration(recordedMs)}
              </span>
              <button disabled={recordedCount === 0 || recording} onClick={onExport}>
                Exporter CSV
              </button>
              <button
                disabled={recordedCount === 0 || recording}
                onClick={() => live.loadReplay('enregistrement', frameBuffer.recorded.slice())}
                title="Rejouer l'enregistrement en cours de session"
              >
                Rejouer
              </button>
            </div>
          )}

          <div className="tool-group">
            <button onClick={() => fileRef.current?.click()}>Importer CSV…</button>
            <input
              ref={fileRef}
              type="file"
              accept=".csv,text/csv"
              style={{ display: 'none' }}
              onChange={(e) => {
                const f = e.target.files?.[0];
                if (f) {
                  void onImport(f);
                }
                e.target.value = '';
              }}
            />
          </div>

          {replay && (
            <div className="replay-bar">
              <span className="tag replay" title={replay.name}>
                REPLAY
              </span>
              {replay.playing ? (
                <button onClick={() => live.pauseReplay()}>⏸</button>
              ) : (
                <button onClick={() => live.playReplay()}>▶</button>
              )}
              <input
                type="range"
                min={0}
                max={Math.max(0, replay.frames.length - 1)}
                value={replay.index}
                onChange={(e) => live.seekReplay(Number(e.target.value))}
              />
              <span style={{ fontFamily: 'var(--mono)' }}>
                {formatDuration(replayPos)} / {formatDuration(replayDuration)}
              </span>
              <select
                value={replay.speed}
                onChange={(e) => live.setReplaySpeed(Number(e.target.value))}
              >
                <option value={0.25}>×0.25</option>
                <option value={0.5}>×0.5</option>
                <option value={1}>×1</option>
                <option value={2}>×2</option>
                <option value={4}>×4</option>
              </select>
              <button onClick={() => live.closeReplay()}>Fermer</button>
            </div>
          )}

          <div className="tool-group" style={{ marginLeft: 'auto' }}>
            <label>Fenêtre</label>
            <select
              value={windowSec}
              onChange={(e) => update({ chartWindowSec: Number(e.target.value) })}
            >
              <option value={5}>5 s</option>
              <option value={10}>10 s</option>
              <option value={20}>20 s</option>
              <option value={60}>60 s</option>
              <option value={120}>2 min</option>
            </select>
          </div>
        </div>

        <div className="charts">
          {noData && (
            <div className="empty-hint">
              Connecte le calculateur pour voir les données live, ou importe un log CSV pour le rejouer.
              <br />
              Pendant un replay, le pointeur live des maps suit le log.
            </div>
          )}
          {!noData &&
            visible.map((c) => (
              <ChannelChart
                key={c.id}
                channel={c}
                color={colorOf(c.id)}
                windowSec={windowSec}
              />
            ))}
        </div>
      </section>
    </div>
  );
}
