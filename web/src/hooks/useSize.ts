import { useEffect, useRef, useState } from 'react';

// Tracks the rendered size of an element.
export function useSize<T extends HTMLElement>() {
  const ref = useRef<T | null>(null);
  const [size, setSize] = useState({ width: 0, height: 0 });

  useEffect(() => {
    const el = ref.current;
    if (!el) {
      return;
    }
    const ro = new ResizeObserver((entries) => {
      const box = entries[0].contentRect;
      setSize({
        width: Math.round(box.width),
        height: Math.round(box.height),
      });
    });
    ro.observe(el);
    return () => ro.disconnect();
  }, []);

  return { ref, ...size };
}
