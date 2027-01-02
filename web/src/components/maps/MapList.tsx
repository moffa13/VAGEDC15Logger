import { useMemo, useState } from 'react';
import { useMaps, modifiedCount, pendingCells } from '../../store/mapStore';
import { useLive } from '../../store/liveStore';
import { formatHex } from '../../lib/convert';
import type { MapInfo } from '../../api/types';

export function MapList() {
  const list = useMaps((s) => s.list);
  const docs = useMaps((s) => s.docs);
  const currentId = useMaps((s) => s.currentId);
  const loading = useMaps((s) => s.listLoading);
  const error = useMaps((s) => s.listError);
  const open = useMaps((s) => s.open);
  const loadList = useMaps((s) => s.loadList);
  const connected = useLive((s) => s.status.state === 'connected');
  const [query, setQuery] = useState('');

  const groups = useMemo(() => {
    const q = query.trim().toLowerCase();
    const filtered = list.filter((m) => {
      if (!q) {
        return true;
      }
      return (
        m.name.toLowerCase().includes(q) ||
        m.category.toLowerCase().includes(q) ||
        (m.description ?? '').toLowerCase().includes(q) ||
        formatHex(m.address).toLowerCase().includes(q)
      );
    });
    const byCat = new Map<string, MapInfo[]>();
    for (const m of filtered) {
      const arr = byCat.get(m.category) ?? [];
      arr.push(m);
      byCat.set(m.category, arr);
    }
    return [...byCat.entries()];
  }, [list, query]);

  return (
    <aside className="maplist">
      <div className="maplist-search">
        <input
          type="search"
          placeholder="Rechercher (nom, catégorie, adresse)…"
          value={query}
          onChange={(e) => setQuery(e.target.value)}
        />
      </div>
      <div className="maplist-items">
        {loading && <div className="empty-hint">Chargement…</div>}
        {error && (
          <div className="error-box">
            {error}
            <div>
              <button onClick={() => void loadList()}>Réessayer</button>
            </div>
          </div>
        )}
        {!loading && !error && list.length === 0 && (
          <div className="empty-hint">Aucune map reçue du backend.</div>
        )}
        {groups.map(([cat, maps]) => (
          <div key={cat}>
            <div className="maplist-cat">{cat}</div>
            {maps.map((m) => {
              const doc = docs[m.id];
              const mod = doc ? modifiedCount(doc) : 0;
              const pending = doc && connected ? pendingCells(doc).length : 0;
              return (
                <button
                  key={m.id}
                  className={'maplist-item' + (m.id === currentId ? ' active' : '')}
                  onClick={() => void open(m.id)}
                  title={m.description}
                >
                  <div className="row1">
                    <span>{m.name}</span>
                    {mod > 0 && (
                      <span className="badge-mod" title="Cellules modifiées par rapport à l'original">
                        {mod}
                      </span>
                    )}
                    {pending > 0 && (
                      <span className="badge-pending" title="Cellules pas encore écrites en RAM">
                        RAM
                      </span>
                    )}
                  </div>
                  <div className="meta">
                    <span>{formatHex(m.address)}</span>
                    <span>
                      {m.cols}×{m.rows}
                    </span>
                    <span>{m.unit}</span>
                  </div>
                </button>
              );
            })}
          </div>
        ))}
      </div>
    </aside>
  );
}
