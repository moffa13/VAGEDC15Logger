import { useLive } from '../store/liveStore';

const STRIP = ['rpm', 'pedal', 'iq', 'maf', 'boost', 'boostSp', 'soi', 'coolant'];

// Bottom strip with the most useful live values, always visible.
export function StatusBar() {
  const latest = useLive((s) => s.latest);
  const channels = useLive((s) => s.channels);
  const source = useLive((s) => s.source);
  const replay = useLive((s) => s.replay);
  const recording = useLive((s) => s.recording);

  const shown = channels.filter((c) => STRIP.includes(c.id));

  return (
    <footer className="statusbar">
      {replay ? (
        <span className="tag replay">REPLAY</span>
      ) : latest && source === 'live' ? (
        <span className="tag live">LIVE</span>
      ) : (
        <span className="tag">—</span>
      )}
      {recording && <span className="tag err">● REC</span>}
      {shown.map((c) => {
        const v = latest?.values[c.id];
        return (
          <span key={c.id} className="ch">
            {c.name} <b>{v === undefined ? '—' : v.toFixed(c.decimals)}</b> {c.unit}
          </span>
        );
      })}
    </footer>
  );
}
