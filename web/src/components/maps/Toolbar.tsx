import type { MapDoc } from '../../store/mapStore';
import { useMaps, pendingCells } from '../../store/mapStore';
import { useSettings } from '../../store/settingsStore';
import { useLive } from '../../store/liveStore';
import type { MapOp } from '../../lib/mapOps';

interface Props {
  doc: MapDoc;
  valueText: string;
  setValueText: (v: string) => void;
  hasSelection: boolean;
  requestOp: (op: MapOp) => void;
}

export function Toolbar({ doc, valueText, setValueText, hasSelection, requestOp }: Props) {
  const undo = useMaps((s) => s.undo);
  const redo = useMaps((s) => s.redo);
  const selectAll = useMaps((s) => s.selectAll);
  const clearSelection = useMaps((s) => s.clearSelection);
  const pushRam = useMaps((s) => s.pushRam);
  const settings = useSettings((s) => s.settings);
  const update = useSettings((s) => s.update);
  const connected = useLive((s) => s.status.state === 'connected');

  const id = doc.info.id;
  const value = Number(valueText.replace(',', '.'));
  const valueOk = Number.isFinite(value);
  const canApply = hasSelection && valueOk;
  const pending = pendingCells(doc).length;

  let ramTag: React.ReactNode;
  if (!connected) {
    ramTag = <span className="tag">RAM : hors ligne</span>;
  } else if (doc.pushError) {
    ramTag = <span className="tag err" title={doc.pushError}>RAM : erreur</span>;
  } else if (doc.pushing) {
    ramTag = <span className="tag warn">RAM : écriture…</span>;
  } else if (pending > 0) {
    ramTag = <span className="tag warn">RAM : {pending} en attente</span>;
  } else {
    ramTag = <span className="tag live">RAM synchronisée</span>;
  }

  return (
    <div className="toolbar">
      <div className="tool-group">
        <label>Valeur</label>
        <input
          type="number"
          step="any"
          value={valueText}
          onChange={(e) => setValueText(e.target.value)}
          title="Valeur utilisée par + − % × ="
        />
        <button
          disabled={!canApply}
          onClick={() => requestOp({ kind: 'add', value })}
          title="Ajouter la valeur (touche +)"
        >
          +
        </button>
        <button
          disabled={!canApply}
          onClick={() => requestOp({ kind: 'sub', value })}
          title="Soustraire la valeur (touche −)"
        >
          −
        </button>
        <button
          disabled={!canApply}
          onClick={() => requestOp({ kind: 'pct', value })}
          title="Modifier de valeur % (ex. 5 = +5 %, -5 = −5 %)"
        >
          %
        </button>
        <button
          disabled={!canApply}
          onClick={() => requestOp({ kind: 'mul', value })}
          title="Multiplier par la valeur"
        >
          ×
        </button>
        <button
          disabled={!canApply}
          onClick={() => requestOp({ kind: 'set', value })}
          title="Fixer toutes les cellules sélectionnées à la valeur"
        >
          =
        </button>
      </div>

      <div className="tool-sep" />

      <div className="tool-group">
        <button
          disabled={!hasSelection}
          onClick={() =>
            requestOp({
              kind: 'smooth',
              strength: settings.smoothStrength,
              passes: settings.smoothPasses,
            })
          }
          title="Lisser la sélection (touche S)"
        >
          Lisser
        </button>
        <label title="Force du lissage">Force</label>
        <input
          type="range"
          min={0.1}
          max={1}
          step={0.05}
          value={settings.smoothStrength}
          onChange={(e) => update({ smoothStrength: Number(e.target.value) })}
        />
        <label title="Nombre de passes">Passes</label>
        <input
          type="number"
          min={1}
          max={10}
          style={{ width: 52 }}
          value={settings.smoothPasses}
          onChange={(e) =>
            update({
              smoothPasses: Math.max(1, Math.min(10, Number(e.target.value) || 1)),
            })
          }
        />
      </div>

      <div className="tool-sep" />

      <div className="tool-group">
        <label>Interpoler</label>
        <button
          disabled={!hasSelection}
          onClick={() => requestOp({ kind: 'interpH' })}
          title="Interpolation horizontale entre les extrémités de chaque ligne sélectionnée (touche H)"
        >
          ↔
        </button>
        <button
          disabled={!hasSelection || doc.info.rows < 2}
          onClick={() => requestOp({ kind: 'interpV' })}
          title="Interpolation verticale entre les extrémités de chaque colonne sélectionnée (touche V)"
        >
          ↕
        </button>
        <button
          disabled={!hasSelection || doc.info.rows < 2}
          onClick={() => requestOp({ kind: 'interpBi' })}
          title="Interpolation bilinéaire depuis les 4 coins de la sélection (touche B)"
        >
          ⊞
        </button>
        <button
          disabled={!hasSelection}
          onClick={() => requestOp({ kind: 'restore', original: doc.original })}
          title="Remettre les valeurs d'origine sur la sélection"
        >
          Original
        </button>
      </div>

      <div className="tool-sep" />

      <div className="tool-group">
        <button onClick={() => selectAll(id)} title="Tout sélectionner (Ctrl+A)">
          Tout
        </button>
        <button onClick={() => clearSelection(id)} title="Désélectionner (Échap)">
          Aucun
        </button>
        <button
          disabled={doc.undo.length === 0}
          onClick={() => undo(id)}
          title="Annuler (Ctrl+Z)"
        >
          ↶
        </button>
        <button
          disabled={doc.redo.length === 0}
          onClick={() => redo(id)}
          title="Refaire (Ctrl+Y)"
        >
          ↷
        </button>
      </div>

      <div className="tool-sep" />

      <div className="tool-group">
        {ramTag}
        <label title="Envoyer chaque modification en RAM automatiquement">
          <input
            type="checkbox"
            checked={settings.autoPushRam}
            onChange={(e) => update({ autoPushRam: e.target.checked })}
          />{' '}
          Auto
        </label>
        <button
          className="primary"
          disabled={!connected || pending === 0 || doc.pushing}
          onClick={() => void pushRam(id)}
          title="Écrire les cellules modifiées dans la RAM du calculateur"
        >
          Pousser en RAM
        </button>
      </div>
    </div>
  );
}
