import { useLayoutEffect, useMemo, useRef, useState } from 'react';
import { Canvas, type ThreeEvent } from '@react-three/fiber';
import { Html, Line, OrbitControls } from '@react-three/drei';
import * as THREE from 'three';
import { useMaps, type MapDoc } from '../../store/mapStore';
import { toPhys } from '../../lib/convert';
import { heatRgb } from '../../lib/colors';
import { sampleGrid } from '../../lib/interp';
import { emptySelection, normRect, withRect } from '../../lib/selection';
import { useLivePointer } from '../../hooks/useLivePointer';
import { formatAxisValue } from './MapTable';

const W = 10;
const H = 4;

interface Layout {
  depth: number;
  lo: number;
  hi: number;
  x: (c: number) => number;
  z: (r: number) => number;
  y: (v: number) => number;
}

function makeLayout(doc: MapDoc, phys: number[][], orig: number[][]): Layout {
  const { rows, cols } = doc.info;
  const depth = rows > 1 ? Math.max(4, Math.min(10, (W * rows) / cols)) : 0;
  let lo = Infinity;
  let hi = -Infinity;
  for (const grid of [phys, orig]) {
    for (const row of grid) {
      for (const v of row) {
        lo = Math.min(lo, v);
        hi = Math.max(hi, v);
      }
    }
  }
  return {
    depth,
    lo,
    hi,
    x: (c) => (cols > 1 ? c / (cols - 1) : 0.5) * W - W / 2,
    // Row 0 is at the front, so surfaces rising with the Y axis rise away from the camera.
    z: (r) => depth / 2 - (rows > 1 ? r / (rows - 1) : 0.5) * depth,
    y: (v) => (hi > lo ? ((v - lo) / (hi - lo)) * H : H / 2),
  };
}

function Surface({ grid, layout, ghost }: { grid: number[][]; layout: Layout; ghost?: boolean }) {
  const geometry = useMemo(() => {
    const rows = grid.length;
    const cols = grid[0].length;
    const positions: number[] = [];
    const colors: number[] = [];
    const indices: number[] = [];
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < cols; c++) {
        const v = grid[r][c];
        positions.push(layout.x(c), layout.y(v), layout.z(r));
        const t = layout.hi > layout.lo ? (v - layout.lo) / (layout.hi - layout.lo) : 0.5;
        const [cr, cg, cb] = heatRgb(t);
        colors.push(cr, cg, cb);
      }
    }
    for (let r = 0; r < rows - 1; r++) {
      for (let c = 0; c < cols - 1; c++) {
        const a = r * cols + c;
        const b = a + 1;
        const d = a + cols;
        const e = d + 1;
        indices.push(a, d, b, b, d, e);
      }
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(positions, 3));
    g.setAttribute('color', new THREE.Float32BufferAttribute(colors, 3));
    g.setIndex(indices);
    g.computeVertexNormals();
    return g;
  }, [grid, layout]);

  if (ghost) {
    return (
      <mesh geometry={geometry}>
        <meshBasicMaterial
          color="#8b94a3"
          wireframe
          transparent
          opacity={0.25}
        />
      </mesh>
    );
  }
  return (
    <>
      <mesh geometry={geometry}>
        <meshStandardMaterial
          vertexColors
          side={THREE.DoubleSide}
          roughness={0.8}
          metalness={0}
          transparent
          opacity={0.92}
        />
      </mesh>
      <mesh geometry={geometry}>
        <meshBasicMaterial
          color="#000000"
          wireframe
          transparent
          opacity={0.35}
        />
      </mesh>
    </>
  );
}

interface PointsProps {
  doc: MapDoc;
  phys: number[][];
  layout: Layout;
}

function Points({ doc, phys, layout }: PointsProps) {
  const ref = useRef<THREE.InstancedMesh>(null);
  const setSelection = useMaps((s) => s.setSelection);
  const { rows, cols } = doc.info;
  const count = rows * cols;

  useLayoutEffect(() => {
    const mesh = ref.current;
    if (!mesh) {
      return;
    }
    const m = new THREE.Matrix4();
    const color = new THREE.Color();
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < cols; c++) {
        const i = r * cols + c;
        const selected = doc.sel[r][c];
        const s = selected ? 1.6 : 1;
        m.makeScale(s, s, s);
        m.setPosition(layout.x(c), layout.y(phys[r][c]), layout.z(r));
        mesh.setMatrixAt(i, m);
        color.set(selected ? '#ffd84d' : '#e6edf3');
        mesh.setColorAt(i, color);
      }
    }
    mesh.instanceMatrix.needsUpdate = true;
    if (mesh.instanceColor) {
      mesh.instanceColor.needsUpdate = true;
    }
    // Raycasting uses the bounding sphere, which must follow the edited heights.
    mesh.computeBoundingSphere();
  }, [doc.sel, phys, layout, rows, cols]);

  const onClick = (e: ThreeEvent<MouseEvent>) => {
    // Ignore clicks that were really orbit drags.
    if (e.delta > 4 || e.instanceId === undefined) {
      return;
    }
    e.stopPropagation();
    const cell = {
      r: Math.floor(e.instanceId / cols),
      c: e.instanceId % cols,
    };
    const additive = e.nativeEvent.ctrlKey || e.nativeEvent.metaKey;
    if (e.nativeEvent.shiftKey && doc.anchor) {
      const base = additive ? doc.sel : emptySelection(rows, cols);
      setSelection(doc.info.id, withRect(base, normRect(doc.anchor, cell), true));
      return;
    }
    const base = additive ? doc.sel : emptySelection(rows, cols);
    const value = additive ? !doc.sel[cell.r][cell.c] : true;
    setSelection(doc.info.id, withRect(base, normRect(cell, cell), value), cell);
  };

  return (
    <instancedMesh
      ref={ref}
      args={[undefined, undefined, count]}
      onClick={onClick}
    >
      <sphereGeometry args={[0.08, 10, 10]} />
      <meshBasicMaterial />
    </instancedMesh>
  );
}

function LivePointer3D({ doc, phys, layout }: PointsProps) {
  const { pos, trail } = useLivePointer(doc);
  if (!pos) {
    return null;
  }
  const point = (fr: number, fc: number): [number, number, number] => [
    layout.x(fc),
    layout.y(sampleGrid(phys, fr, fc)) + 0.05,
    layout.z(fr),
  ];
  const trailPoints = trail.map((p) => point(p.fr, p.fc));
  return (
    <>
      {trailPoints.length > 1 && (
        <Line
          points={trailPoints}
          color="#ff4fd8"
          lineWidth={2}
          transparent
          opacity={0.6}
        />
      )}
      <mesh position={point(pos.fr, pos.fc)}>
        <sphereGeometry args={[0.18, 16, 16]} />
        <meshBasicMaterial color="#ff4fd8" />
      </mesh>
    </>
  );
}

function AxisLabels({ doc, layout }: { doc: MapDoc; layout: Layout }) {
  const { rows, cols } = doc.info;
  const zFront = layout.depth / 2 + 0.6;
  const xRight = W / 2 + 0.6;
  const labels: React.ReactNode[] = [];
  const xs = [0, Math.floor((cols - 1) / 2), cols - 1];
  for (const c of new Set(xs)) {
    labels.push(
      <Html key={`x${c}`} position={[layout.x(c), 0, zFront]} center>
        <div className="label3d">{formatAxisValue(doc.x.values[c], doc.x.values)}</div>
      </Html>,
    );
  }
  labels.push(
    <Html key="xname" position={[0, -0.6, zFront + 0.4]} center>
      <div className="label3d">{doc.x.name} ({doc.x.unit})</div>
    </Html>,
  );
  if (rows > 1) {
    const ys = [0, Math.floor((rows - 1) / 2), rows - 1];
    for (const r of new Set(ys)) {
      labels.push(
        <Html key={`y${r}`} position={[xRight, 0, layout.z(r)]} center>
          <div className="label3d">{formatAxisValue(doc.y.values[r], doc.y.values)}</div>
        </Html>,
      );
    }
    labels.push(
      <Html key="yname" position={[xRight + 0.8, -0.6, 0]} center>
        <div className="label3d">{doc.y.name} ({doc.y.unit})</div>
      </Html>,
    );
  }
  labels.push(
    <Html key="zlo" position={[-W / 2 - 0.6, 0, -layout.depth / 2]} center>
      <div className="label3d">{layout.lo.toFixed(doc.info.decimals)}</div>
    </Html>,
    <Html key="zhi" position={[-W / 2 - 0.6, H, -layout.depth / 2]} center>
      <div className="label3d">{layout.hi.toFixed(doc.info.decimals)} {doc.info.unit}</div>
    </Html>,
  );
  return <>{labels}</>;
}

export function Map3D({ doc }: { doc: MapDoc }) {
  const [showOriginal, setShowOriginal] = useState(false);
  const { info } = doc;
  const phys = useMemo(
    () => doc.raw.map((row) => row.map((v) => toPhys(info, v))),
    [doc.raw, info],
  );
  const orig = useMemo(
    () => doc.original.map((row) => row.map((v) => toPhys(info, v))),
    [doc.original, info],
  );
  const layout = useMemo(() => makeLayout(doc, phys, orig), [doc, phys, orig]);
  const isCurve = info.rows === 1;

  const curvePoints = useMemo(
    () => phys[0].map((v, c) => [layout.x(c), layout.y(v), 0] as [number, number, number]),
    [phys, layout],
  );

  return (
    <div className="view3d">
      <Canvas
        camera={{
          position: [W * 0.55, H * 2, Math.max(layout.depth, 4) * 1.3 + 11],
          fov: 40,
        }}
      >
        <ambientLight intensity={0.8} />
        <directionalLight position={[5, 10, 7]} intensity={1.2} />
        <group position={[0, -H / 2, 0]}>
          {isCurve ? (
            <Line points={curvePoints} color="#4fa3ff" lineWidth={2} />
          ) : (
            <>
              <Surface grid={phys} layout={layout} />
              {showOriginal && <Surface grid={orig} layout={layout} ghost />}
            </>
          )}
          <Points doc={doc} phys={phys} layout={layout} />
          <LivePointer3D doc={doc} phys={phys} layout={layout} />
          <AxisLabels doc={doc} layout={layout} />
          <gridHelper
            args={[W + 1, 10, '#2c333e', '#1d222a']}
            position={[0, -0.01, 0]}
          />
        </group>
        <OrbitControls makeDefault enableDamping />
      </Canvas>
      <div className="view3d-hint">
        Clic : sélection · Ctrl : ajouter/retirer · Shift : rectangle · Glisser : rotation · Molette : zoom
      </div>
      {!isCurve && (
        <label style={{ position: 'absolute', right: 10, top: 8, color: 'var(--text-dim)' }}>
          <input
            type="checkbox"
            checked={showOriginal}
            onChange={(e) => setShowOriginal(e.target.checked)}
          />{' '}
          Original (fantôme)
        </label>
      )}
    </div>
  );
}
