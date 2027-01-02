import { useState } from 'react';
import { MapsPage } from './pages/MapsPage';
import { LogsPage } from './pages/LogsPage';
import { SettingsPage } from './pages/SettingsPage';
import { ConnectionBadge } from './components/ConnectionBadge';
import { StatusBar } from './components/StatusBar';

type Page = 'maps' | 'logs' | 'settings';

const PAGES: { id: Page; label: string }[] = [
  { id: 'maps', label: 'Maps' },
  { id: 'logs', label: 'Logs' },
  { id: 'settings', label: 'Paramètres' },
];

export function App() {
  const [page, setPage] = useState<Page>('maps');

  return (
    <div className="app">
      <header className="topbar">
        <div className="brand">
          EDC15 <span>Tuner</span>
        </div>
        <nav className="nav">
          {PAGES.map((p) => (
            <button
              key={p.id}
              className={page === p.id ? 'active' : ''}
              onClick={() => setPage(p.id)}
            >
              {p.label}
            </button>
          ))}
        </nav>
        <div className="spacer" />
        <ConnectionBadge />
      </header>

      {page === 'maps' && <MapsPage />}
      {page === 'logs' && <LogsPage />}
      {page === 'settings' && <SettingsPage />}

      <StatusBar />
    </div>
  );
}
