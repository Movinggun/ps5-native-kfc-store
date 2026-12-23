import type { NativeStoreV2PreviewTab, NativeStoreV2Section,
  NativeStoreV2Tab } from './api';

const spans = { full: 6, half: 3, third: 2 };
const heights = { compact: 82, standard: 120, tall: 168 };

function artwork(section: NativeStoreV2Section,
  preview?: NativeStoreV2PreviewTab['sections'][number]): string {
  const game = preview?.featured;
  if (!game) return '';
  if (section.artworkMode === 'cover') return game.coverUrl;
  if (section.artworkMode === 'hero') return game.heroUrl || game.campaignUrl;
  if (section.artworkMode === 'campaign') return game.campaignUrl || game.heroUrl;
  return game.campaignUrl || game.heroUrl || game.tileUrl || game.coverUrl;
}

export default function NativeStoreV2LayoutMap({ tab, preview, selectedSectionId,
  onSelect }: { tab?: NativeStoreV2Tab; preview?: NativeStoreV2PreviewTab;
  selectedSectionId?: string; onSelect: (id: string) => void }) {
  if (!tab) return null;
  const previews = new Map(preview?.sections.map(section =>
    [section.id, section]) || []);
  return <div className="surface-panel native-store-v2-layout-map">
    <div className="native-store-heading"><h3>{tab.label} layout</h3>
      <span>{tab.sections.length} sections · {tab.visible ? 'Shown' : 'Hidden tab'}</span></div>
    <p>Preview section order and size. Select a section to edit it.</p>
    <div className="native-store-v2-layout-grid">
      {tab.sections.map(section => {
        const live = previews.get(section.id);
        const art = artwork(section, live);
        return <button key={section.id} type="button"
          className={`native-store-v2-layout-tile${section.id === selectedSectionId ? ' selected' : ''}${!section.visible ? ' hidden' : ''}`}
          style={{ gridColumn: `span ${spans[section.layout.width]}`,
            minHeight: heights[section.layout.height] }}
          aria-label={`Edit ${section.title}`}
          onClick={() => onSelect(section.id)}>
          {art && <img src={art} alt="" />}
          <span className="native-store-v2-layout-tile-content">
            <strong>{section.headline || section.title}</strong>
            <small>{section.type} · {section.layout.width} · {section.layout.height}
              {!section.visible ? ' · hidden' : ''}</small>
            {live?.featured && <small>{live.featured.name}</small>}
          </span>
        </button>;
      })}
    </div>
  </div>;
}
