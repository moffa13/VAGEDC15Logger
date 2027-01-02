import { useLive } from '../store/liveStore';
import { useSettings } from '../store/settingsStore';
import { cancelReconnect, connectEcu, disconnectEcu } from '../services/backendService';

export function ConnectionBadge() {
  const status = useLive((s) => s.status);
  const settings = useSettings((s) => s.settings);

  let dotClass = '';
  let title = '';
  let detail = '';

  if (!status.backendOnline) {
    dotClass = 'offline';
    title = 'Backend hors ligne';
    detail = settings.backendKind === 'ws' ? `${settings.wsUrl} injoignable` : '';
  } else {
    switch (status.state) {
      case 'disconnected':
        title = 'Calculateur déconnecté';
        detail = `${settings.connection.protocol} · ${settings.connection.port || 'aucun port'}`;
        break;
      case 'connecting':
        dotClass = 'connecting';
        title = 'Connexion…';
        detail = `${status.protocol ?? ''} · ${status.port ?? ''}`;
        break;
      case 'connected':
        dotClass = 'connected';
        title = status.ecu ? `Connecté · ${status.ecu.partNumber}` : 'Connecté';
        detail = [
          status.protocol,
          status.port,
          status.sampleRate ? `${status.sampleRate.toFixed(0)} Hz` : null,
        ]
          .filter(Boolean)
          .join(' · ');
        break;
      case 'error':
        dotClass = 'error';
        title = 'Erreur de connexion';
        detail = status.error ?? '';
        break;
    }
  }

  const busy = status.state === 'connecting';
  const connected = status.state === 'connected';

  return (
    <div className="conn">
      <div className="conn-text">
        <span>{title}</span>
        {detail && <small>{detail}</small>}
      </div>
      <span className={`dot ${dotClass}`} />
      {connected ? (
        <button onClick={() => void disconnectEcu()}>Déconnecter</button>
      ) : busy ? (
        <button onClick={() => {
          cancelReconnect();
          void disconnectEcu();
        }}
        >
          Annuler
        </button>
      ) : (
        <button
          className="primary"
          disabled={!status.backendOnline}
          onClick={() => void connectEcu()}
        >
          Connecter
        </button>
      )}
    </div>
  );
}
