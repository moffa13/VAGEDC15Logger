import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// The real C++ backend is expected on localhost:8080 (see PROTOCOL.md).
// The dev server proxies /ws to it so the frontend can use a relative URL.
export default defineConfig({
  plugins: [react()],
  base: './',
  server: {
    proxy: {
      '/ws': {
        target: 'ws://localhost:8080',
        ws: true,
      },
    },
  },
});
