import { useEffect, useState } from 'react';
import { useSettings, type BackendKind } from '../store/settingsStore';
import { useLive } from '../store/liveStore';
import { getBackend, initBackend } from '../services/backendService';
import type { Protocol } from '../api/types';

const BAUDRATES: Record<Protocol, number[]> = {
  KWP1281: [9600, 10400],
  KWP2000: [10400, 38400, 57600, 115200, 124800],
};

export function SettingsPage() {
  const settings = useSettings((s) => s.settings);
  const update = useSettings((s) => s.update);
  const updateConnection = useSettings((s) => s.updateConnection);
  const reset = useSettings((s) => s.reset);
  const status = useLive((s) => s.status);

  const [ports, setPorts] = useState<string[]>([]);
  const [portsError, setPortsError] = useState<string | null>(null);
  const [backendKind, setBackendKind] = useState<BackendKind>(settings.backendKind);
  const [wsUrl, setWsUrl] = useState(settings.wsUrl);

  const conn = settings.connection;
  const locked = status.state === 'connected' || status.state === 'connecting';
  const backendDirty = backendKind !== settings.backendKind || wsUrl !== settings.wsUrl;

  const refreshPorts = async () => {
    setPortsError(null);
    try {
      setPorts(await getBackend().listPorts());
    } catch (e) {
      setPorts([]);
      setPortsError(e instanceof Error ? e.message : String(e));
    }
  };

  useEffect(() => {
    if (status.backendOnline) {
      void refreshPorts();
    }
  }, [status.backendOnline]);

  const applyBackend = () => {
    update({
      backendKind,
      wsUrl,
    });
    initBackend(backendKind, wsUrl);
  };

  return (
    <div className="settings-page">
      <div className="settings-grid">
        <section className="card">
          <h3>Backend</h3>
          <div className="field">
            <span>Source</span>
            <select
              value={backendKind}
              onChange={(e) => setBackendKind(e.target.value as BackendKind)}
            >
              <option value="mock">Simulé (données factices)</option>
              <option value="ws">Backend C++ (WebSocket)</option>
            </select>
          </div>
          <div className="field">
            <span>URL WebSocket</span>
            <input
              type="text"
              value={wsUrl}
              disabled={backendKind !== 'ws'}
              onChange={(e) => setWsUrl(e.target.value)}
              placeholder="/ws ou ws://localhost:8080/ws"
            />
          </div>
          <div className="field">
            <span>État</span>
            <span>
              {status.backendOnline ? (
                <span className="tag live">en ligne</span>
              ) : (
                <span className="tag err">hors ligne</span>
              )}
            </span>
          </div>
          <button className="primary" disabled={!backendDirty} onClick={applyBackend}>
            Appliquer
          </button>{' '}
          <small style={{ color: 'var(--text-dim)' }}>
            Changer de backend ferme les maps ouvertes.
          </small>
        </section>

        <section className="card">
          <h3>Connexion calculateur</h3>
          <div className="field">
            <span>Protocole</span>
            <select
              value={conn.protocol}
              disabled={locked}
              onChange={(e) => {
                const protocol = e.target.value as Protocol;
                updateConnection({
                  protocol,
                  baudrate: 10400,
                });
              }}
            >
              <option value="KWP2000">KWP2000</option>
              <option value="KWP1281">KWP1281</option>
            </select>
          </div>
          <div className="field">
            <span>Port</span>
            <div className="inline">
              <select
                value={ports.includes(conn.port) ? conn.port : ''}
                disabled={locked}
                onChange={(e) => updateConnection({ port: e.target.value })}
              >
                <option value="">—</option>
                {ports.map((p) => (
                  <option key={p} value={p}>
                    {p}
                  </option>
                ))}
              </select>
              <input
                type="text"
                value={conn.port}
                disabled={locked}
                style={{ width: 120 }}
                onChange={(e) => updateConnection({ port: e.target.value })}
              />
              <button onClick={() => void refreshPorts()} title="Rafraîchir la liste des ports">
                ↻
              </button>
            </div>
          </div>
          {portsError && <div className="error-box">{portsError}</div>}
          <div className="field">
            <span>Débit (baud)</span>
            <select
              value={conn.baudrate}
              disabled={locked}
              onChange={(e) => updateConnection({ baudrate: Number(e.target.value) })}
            >
              {BAUDRATES[conn.protocol].map((b) => (
                <option key={b} value={b}>
                  {b}
                </option>
              ))}
            </select>
          </div>
          <div className="field">
            <span>Reconnexion auto</span>
            <label>
              <input
                type="checkbox"
                checked={conn.autoReconnect}
                onChange={(e) => updateConnection({ autoReconnect: e.target.checked })}
              />{' '}
              <small>réessayer toutes les 3 s si le lien tombe</small>
            </label>
          </div>
          {locked && (
            <small style={{ color: 'var(--text-dim)' }}>
              Déconnecte-toi pour modifier ces réglages.
            </small>
          )}
        </section>

        <section className="card">
          <h3>Calculateur</h3>
          {status.ecu ? (
            <div className="kv">
              <span>Référence</span>
              <span>{status.ecu.partNumber}</span>
              <span>Logiciel</span>
              <span>{status.ecu.softwareVersion}</span>
              {status.ecu.hardwareNumber && (
                <>
                  <span>Matériel</span>
                  <span>{status.ecu.hardwareNumber}</span>
                </>
              )}
              {status.ecu.description && (
                <>
                  <span>Description</span>
                  <span>{status.ecu.description}</span>
                </>
              )}
              <span>Protocole</span>
              <span>{status.protocol}</span>
              <span>Port</span>
              <span>{status.port}</span>
              <span>Fréquence live</span>
              <span>{status.sampleRate ? `${status.sampleRate.toFixed(1)} Hz` : '—'}</span>
            </div>
          ) : (
            <p style={{ color: 'var(--text-dim)' }}>
              Pas connecté. Les infos du calculateur apparaîtront ici après la connexion.
            </p>
          )}
        </section>

        <section className="card">
          <h3>Édition & live tuning</h3>
          <div className="field">
            <span>Écriture RAM auto</span>
            <label>
              <input
                type="checkbox"
                checked={settings.autoPushRam}
                onChange={(e) => update({ autoPushRam: e.target.checked })}
              />{' '}
              <small>chaque modif part en RAM immédiatement</small>
            </label>
          </div>
          <div className="field">
            <span>Confirmer au-delà de</span>
            <div className="inline">
              <input
                type="number"
                min={0}
                max={1000}
                style={{ width: 80 }}
                value={settings.confirmAbovePct}
                onChange={(e) => update({ confirmAbovePct: Math.max(0, Number(e.target.value) || 0) })}
              />
              <small>% de variation sur une cellule (0 = jamais)</small>
            </div>
          </div>
          <div className="field">
            <span>Lissage par défaut</span>
            <div className="inline">
              <input
                type="number"
                min={0.1}
                max={1}
                step={0.05}
                style={{ width: 80 }}
                value={settings.smoothStrength}
                onChange={(e) => update({ smoothStrength: Number(e.target.value) || 0.5 })}
              />
              <small>force</small>
              <input
                type="number"
                min={1}
                max={10}
                style={{ width: 60 }}
                value={settings.smoothPasses}
                onChange={(e) => update({ smoothPasses: Math.max(1, Number(e.target.value) || 1) })}
              />
              <small>passes</small>
            </div>
          </div>
        </section>

        <section className="card">
          <h3>Affichage</h3>
          <div className="field">
            <span>Traînée du pointeur</span>
            <div className="inline">
              <input
                type="number"
                min={1}
                max={200}
                style={{ width: 80 }}
                value={settings.trailLength}
                onChange={(e) => update({ trailLength: Math.max(1, Number(e.target.value) || 1) })}
              />
              <small>échantillons</small>
            </div>
          </div>
          <div className="field">
            <span>Fenêtre des graphes</span>
            <div className="inline">
              <input
                type="number"
                min={2}
                max={600}
                style={{ width: 80 }}
                value={settings.chartWindowSec}
                onChange={(e) => update({ chartWindowSec: Math.max(2, Number(e.target.value) || 20) })}
              />
              <small>secondes</small>
            </div>
          </div>
          <button onClick={reset}>Réinitialiser tous les paramètres</button>
        </section>
      </div>
    </div>
  );
}
