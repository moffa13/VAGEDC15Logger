import React from 'react';
import ReactDOM from 'react-dom/client';
import { App } from './App';
import { initBackend } from './services/backendService';
import { useSettings } from './store/settingsStore';
import './styles.css';

const { backendKind, wsUrl } = useSettings.getState().settings;
initBackend(backendKind, wsUrl);

ReactDOM.createRoot(document.getElementById('root')!).render(
  <React.StrictMode>
    <App />
  </React.StrictMode>,
);
