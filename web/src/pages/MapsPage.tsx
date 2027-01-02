import { MapList } from '../components/maps/MapList';
import { MapEditor } from '../components/maps/MapEditor';

export function MapsPage() {
  return (
    <div className="maps-page">
      <MapList />
      <MapEditor />
    </div>
  );
}
