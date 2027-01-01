import { useEffect, useMemo, useRef, useState } from 'react';
import type { DragEvent } from 'react';
import { ArrowDown, ArrowLeft, ArrowRight, ArrowUp, Check, Columns3, Layers, LayoutDashboard, Monitor, GripVertical, Heart, LoaderCircle, MoreHorizontal, RefreshCw, RotateCcw, Save, Search, ShoppingCart, Trash2 } from 'lucide-react';
import { useUnsavedChanges } from './drafts';
import StorePreviewWorkspace from './StorePreviewWorkspace';
import StoreEditorNavigation, { type EditorTask } from './StoreEditorNavigation';
import { api, ApiError } from './api';
import type { NativeStoreLayout, NativeStoreLayoutResponse, NativeStorePreviewTab,
  NativeStoreProduct, NativeStoreSection, NativeStoreTab } from './api';
import NativeStoreV2DraftEditor from './NativeStoreV2DraftEditor';

const pools: Array<{ value: NativeStoreSection['pool']; label: string }> = [
  { value: 'auto', label: 'Original shelf rule' },
  { value: 'all', label: 'All packages' },
  { value: 'base', label: 'Base games' },
  { value: 'ps5', label: 'PS5 games' },
  { value: 'ps4', label: 'PS4 games' },
  { value: 'update', label: 'Game updates' },
  { value: 'dlc', label: 'Add-ons' },
  { value: 'extras', label: 'Updates and add-ons' },
];

// The captured Store has no independent banner media or copy in these slots.
// Their visible content comes from the selected catalog shelf/grid instead.
const catalogOnlySections = new Set([
  'LATEST/LATESTTOP10', 'LATEST/LATESTBYP',
  'LATEST/LATESTUPSELLRECS', 'LATEST/LATESTNAVNEW',
  'LATEST/PRE-ORDERS', 'LATEST/LATESTNAVEXPAND',
  'LATEST/LATESTNAVTRENDING', 'CLLCTNS/CLLCTNSNAVSOON',
  'CLLCTNS/GAME_DEMO', 'DEALS/DEALSNAVPLUS', 'DEALS/ALL_DEALS',
  'SUBSCRIPTIONS/SUBSGAMECAT', 'SUBSCRIPTIONS/SUBSMONTHLY',
  'BROWSE/BROWSE',
]);
const descriptionSections = new Set([
  'LATEST/LATESTNAVMUSTSEE', 'SUBSCRIPTIONS/SUBSPLUSINTRO',
  'SUBSCRIPTIONS/UBISOFT+', 'SUBSCRIPTIONS/GTA+',
  'SUBSCRIPTIONS/SUBSEAINTRO',
]);
const headinglessSections = new Set([
  'LATEST/LATESTNAVLINKS', 'CLLCTNS/CLLCTNSNAVLINKS',
  'DEALS/DEALSNAVTOP', 'DEALS/DEALSNAVLINKS',
  'SUBSCRIPTIONS/SUBSNAVLINKS',
]);
const fullCatalogSections = new Set([...catalogOnlySections].filter(key => ![
  'LATEST/LATESTTOP10', 'LATEST/LATESTUPSELLRECS', 'LATEST/PRE-ORDERS', 'CLLCTNS/CLLCTNSNAVSOON',
].includes(key)));

function productLabel(product: NativeStoreProduct): string {
  return `${product.name} · ${product.kind.toUpperCase()}${product.platforms.length ?
    ` · ${product.platforms.join('/')}` : ''}`;
}

function move<T>(items: T[], index: number, direction: -1 | 1): T[] {
  const target = index + direction;
  if (target < 0 || target >= items.length) return items;
  const next = [...items];
  [next[index], next[target]] = [next[target], next[index]];
  return next;
}

function moveTo<T>(items: T[], from: number, to: number): T[] {
  if (from < 0 || to < 0 || from >= items.length || to >= items.length || from === to)
    return items;
  const next = [...items];
  next.splice(to, 0, next.splice(from, 1)[0]);
  return next;
}

function artworkFor(section: NativeStorePreviewTab['sections'][number],
  product: NativeStoreProduct | null): string {
  if (!product) return '';
  if (section.artworkMode === 'cover') return product.coverUrl || product.tileUrl;
  if (section.artworkMode === 'hero') return product.heroUrl || product.campaignUrl || product.coverUrl;
  return product.campaignUrl || product.heroUrl || product.coverUrl;
}

function publishedSnapshotKey(value: NativeStoreLayoutResponse): string {
  // A scan can change the catalog without publishing a new layout revision.
  return JSON.stringify([value.revision, value.updatedAt, value.activeSource,
    value.activeLayoutSource, value.activeLayout || value.layout, value.products]);
}

function StoreCanvas({ tabs, tab, preview, selectedSectionKey, onTab, onSection }:
  { tabs: NativeStoreTab[]; tab: NativeStoreTab | undefined;
    preview: NativeStorePreviewTab | null; selectedSectionKey: string;
    onTab: (id: string) => void; onSection: (key: string) => void }) {
  const [slideBySection, setSlideBySection] = useState<Record<string, number>>({});
  const [focusedBySection, setFocusedBySection] = useState<Record<string, number>>({});
  const firstSection = preview?.sections[0];
  const hasLeadCarousel = firstSection?.type === 'carousel' && !!firstSection.slides?.length;
  return <div className="native-store-screen" aria-label="Store page preview">
    <div className="native-store-screen-header">
      <div className="native-store-screen-brand"><span aria-hidden="true">▰</span> PlayStation Store</div>
      <div className="native-store-screen-nav">
        {tabs.filter(item => item.visible).map(item => <button key={item.id}
          className={item.id === tab?.id ? 'current' : ''}
          aria-pressed={item.id === tab?.id} onClick={() => onTab(item.id)}>{item.label}</button>)}
        <div className="native-store-screen-icons" aria-hidden="true">
          <Search /><Heart /><ShoppingCart /><MoreHorizontal />
        </div>
      </div>
    </div>
    {!tab?.visible ? <div className="native-store-screen-empty">This tab is hidden. Restore it to see its Store page.</div> :
      !preview ? <div className="native-store-screen-empty">Preparing this tab from the live catalog…</div> :
      <div className={`native-store-screen-body ${hasLeadCarousel ? 'has-lead-carousel' : ''}`}>
        {preview.sections.map((section, sectionIndex) => {
          const selected = section.key === selectedSectionKey;
          const isCatalog = section.type === 'shelf' || section.type === 'grid' ||
            (!section.type && catalogOnlySections.has(section.key));
          // The stock PS5 games category is internally a GRID, but the Store
          // landing view presents one large horizontal row before the next
          // section. Reserve the dense editor grid for browse-all pages.
          const isGrid = section.key === 'BROWSE/BROWSE' ||
            section.key === 'DEALS/ALL_DEALS';
          const hero = section.featured;
          const background = artworkFor(section, hero);
          const headline = section.headline || hero?.name || section.title;
          const slides = section.slides || [];
          const sectionHeight = Math.max(300,
            ...(section.mediaSlots || []).map(slot => slot.offsetY + slot.height));
          if (section.key === 'BROWSE/BROWSEBYMOODGENRE' && section.cardRows?.length) {
            // The first stock row is the landing row. Later nested rows are
            // alternate carousel states at overlapping coordinates.
            const cards = section.cardRows[0];
            return <section key={section.key}
              className={`native-store-screen-section native-store-screen-discover ${selected ? 'selected' : ''}`}
              aria-label={`${section.title} shelf`}>
              <span className="native-store-screen-section-title">{section.title}</span>
              <span className="native-store-screen-discover-list">
                {cards.map((card, index) => <button type="button"
                  className={`native-store-screen-discover-card ${focusedBySection[section.key] === index ? 'current' : ''}`}
                  key={card.productId || card.url} aria-label={`Preview ${card.label}`}
                  onClick={() => setFocusedBySection(current => ({ ...current, [section.key]: index }))}>
                  {card.url && <img src={card.url} loading="lazy" alt="" />}
                  <span>{card.label}</span>
                </button>)}
              </span>
              <button type="button" className="native-store-screen-edit-cue"
                onClick={() => onSection(section.key)}>Edit shelf</button>
            </section>;
          }
          if (section.type === 'carousel' && slides.length) {
            const slideIndex = (slideBySection[section.key] || 0) % slides.length;
            const slide = slides[slideIndex];
            const canvasWidth = section.canvasWidth || 1920;
            const canvasHeight = section.canvasHeight || 1080;
            // The console reserves a short band between the Store navigation
            // and the carousel content. Keep the backdrop at the top while
            // moving its foreground slots by that same scaled inset.
            const foregroundInset = sectionIndex === 0 ? canvasWidth * 104 / 1920 : 0;
            const bottomInset = sectionIndex === 0 ? canvasWidth * 56 / 1920 : 0;
            const previewHeight = canvasHeight + foregroundInset + bottomInset;
            const position = (slot: { offsetX: number; offsetY: number;
              width: number; height: number }, backdrop = false) => ({
              left: `${slot.offsetX / canvasWidth * 100}%`,
              top: `${(slot.offsetY + (backdrop ? 0 : foregroundInset)) / previewHeight * 100}%`,
              width: `${slot.width / canvasWidth * 100}%`,
              height: `${slot.height / previewHeight * 100}%`,
            });
            return <section key={section.key}
              className={`native-store-screen-carousel ${selected ? 'selected' : ''}`}
              style={{ aspectRatio: `${canvasWidth} / ${previewHeight}` }}
              aria-label={`${section.title} carousel`}>
              <span className="native-store-screen-slide-state">
                Browser preview · slide {slideIndex + 1} of {slides.length}
              </span>
              {!section.mediaSlots?.some(slot => slot.url && (!slot.group || slot.group === slide.id)) &&
                <span className="native-store-art-notice">{slide.product?.name || section.title} · No artwork yet</span>}
              {(section.mediaSlots || []).filter(slot => slot.url &&
                (slot.focusable || !slot.group || slot.group === slide.id)).map((slot, index) => {
                const target = slides.findIndex(item => item.id === slot.group);
                return slot.focusable ? <button type="button" key={index}
                  className={`native-store-screen-carousel-slot thumbnail ${target === slideIndex ? 'current' : ''}`}
                  style={position(slot)} aria-pressed={target === slideIndex}
                  aria-label={`Show ${slides[target]?.product.name || 'game'} slide`}
                  onClick={() => { if (target >= 0) setSlideBySection(current =>
                    ({ ...current, [section.key]: target })); }}>
                  <img src={slot.url} alt="" />
                </button> : <img key={index}
                  className={`native-store-screen-carousel-slot ${slot.width >= canvasWidth ? 'backdrop' : 'feature'}`}
                  style={position(slot, slot.width >= canvasWidth)} src={slot.url} alt="" />;
              })}
              {(section.textSlots || []).filter(slot =>
                !slot.group || slot.group === slide.id).map((slot, index) =>
                <span key={index} className={`native-store-screen-carousel-text ${slot.group ? 'headline' : 'heading'}`}
                  style={position(slot)}>{slot.text}</span>)}
              <button type="button" className="native-store-screen-edit-cue"
                onClick={() => onSection(section.key)}>Edit carousel</button>
            </section>;
          }
          return isCatalog ? <section key={section.key}
            className={`native-store-screen-section native-store-screen-catalog ${isGrid ? 'grid' : ''} ${selected ? 'selected' : ''}`}
            aria-label={`${section.title} shelf`}>
            {!headinglessSections.has(section.key) && <span className="native-store-screen-section-title">{section.title}</span>}
            {section.items.length ? <span className="native-store-screen-card-list">
              {section.items.map((product, index) => {
                const art = product.coverUrl || product.tileUrl || product.heroUrl;
                const focused = index === (focusedBySection[section.key] || 0);
                return <button type="button" className={`native-store-screen-card ${focused ? 'current' : ''}`}
                  key={product.id} aria-pressed={focused} aria-label={`Focus ${product.name}`}
                  onClick={() => setFocusedBySection(current => ({ ...current, [section.key]: index }))}>
                  {art ? <img src={art} loading="lazy" alt="" /> : <span className="native-store-screen-no-art" />}
                  {focused && <span className="native-store-screen-card-label">
                    {product.platforms.includes('PS5') && <small>PS5</small>}
                    <span>{product.name}</span>
                  </span>}
                </button>;
              })}
            </span> : <span className="native-store-screen-empty-shelf">No packages match this shelf yet.</span>}
            <button type="button" className="native-store-screen-edit-cue"
              onClick={() => onSection(section.key)}>Edit shelf</button>
          </section> : section.mediaSlots?.length && section.key !== 'LATEST/LATESTBILLBOARDAD' ?
          <section key={section.key}
            className={`native-store-screen-stock-section ${selected ? 'selected' : ''}`}
            style={{ aspectRatio: `1920 / ${sectionHeight}` }}>
            {section.mediaSlots.map((slot, index) => slot.url && <img key={index}
              className="native-store-screen-stock-image" src={slot.url} alt=""
              style={{ left: `${slot.offsetX / 19.2}%`, top: `${slot.offsetY / sectionHeight * 100}%`,
                width: `${slot.width / 19.2}%`, height: `${slot.height / sectionHeight * 100}%`,
                zIndex: slot.focusable ? 1 : 0 }} />)}
            {!headinglessSections.has(section.key) && <span className="native-store-screen-stock-title">{section.title}</span>}
            <button type="button" className="native-store-screen-edit-cue"
              onClick={() => onSection(section.key)}>Edit section</button>
          </section> : <section key={section.key}
            className={`native-store-screen-section native-store-screen-feature ${sectionIndex === 0 ? 'lead' : ''} ${selected ? 'selected' : ''}`}
            aria-label={`${section.title} banner`}>
            {(section.mediaUrls?.[0] || background) && <img className="native-store-screen-backdrop"
              src={section.mediaUrls?.[0] || background} loading="lazy" alt="" />}
            <span className="native-store-screen-feature-content">
              {!headinglessSections.has(section.key) && <span className="native-store-screen-kicker">{section.title}</span>}
              {!headinglessSections.has(section.key) && <strong>{headline}</strong>}
              {descriptionSections.has(section.key) && <span className="native-store-screen-description">{section.summary || hero?.description}</span>}
              {hero && <span className="native-store-screen-cta">View package</span>}
            </span>
            <button type="button" className="native-store-screen-edit-cue"
              onClick={() => onSection(section.key)}>Edit banner</button>
          </section>;
        })}
      </div>}
  </div>;
}

export default function NativeStoreEditor() {
  const [task, setTask] = useState<EditorTask>('preview');
  const [source, setSource] = useState<NativeStoreLayoutResponse | null>(null);
  const [layout, setLayout] = useState<NativeStoreLayout | null>(null);
  const [activeTabId, setActiveTabId] = useState('');
  const [activeSectionKey, setActiveSectionKey] = useState('');
  const [preview, setPreview] = useState<NativeStorePreviewTab[] | null>(null);
  const [previewSignature, setPreviewSignature] = useState('');
  const [previewing, setPreviewing] = useState(false);
  const [previewError, setPreviewError] = useState('');
  const [previewRequest, setPreviewRequest] = useState(0);
  const [remoteChanged, setRemoteChanged] = useState(false);
  const [syncUnavailable, setSyncUnavailable] = useState(false);
  const [lastCheckedAt, setLastCheckedAt] = useState<number | null>(null);
  const [loading, setLoading] = useState(true);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const [notice, setNotice] = useState('');
  const [productSearch, setProductSearch] = useState('');
  const [excludeSearch, setExcludeSearch] = useState('');
  const [placementProductId, setPlacementProductId] = useState('');
  const [draftView, setDraftView] = useState(false);
  const [dragging, setDragging] = useState<{ kind: 'tab' | 'section' | 'pin'; id: string } | null>(null);
  const [dropTarget, setDropTarget] = useState('');
  const workspaceRef = useRef<HTMLDivElement>(null);
  const catalogRevisionRef = useRef<number | null>(null);
  const liveRef = useRef({ source, layout, busy, loading, draftView,
    activeTabId, activeSectionKey });
  liveRef.current = { source, layout, busy, loading, draftView,
    activeTabId, activeSectionKey };

  function selectSection(key: string) {
    setTask('sections');
    setActiveSectionKey(key);
    window.requestAnimationFrame(() => workspaceRef.current?.scrollIntoView({ behavior: 'smooth', block: 'start' }));
  }

  function applyPublished(next: NativeStoreLayoutResponse) {
    const shownLayout = next.activeLayout || next.layout;
    const { activeTabId: selectedTabId, activeSectionKey: selectedSectionKey } = liveRef.current;
    setSource(next); setLayout(shownLayout);
    setPreview(null); setPreviewSignature('');
    setRemoteChanged(false); setSyncUnavailable(false); setLastCheckedAt(Date.now());
    const tab = shownLayout.tabs.find(item => item.visible && item.id === selectedTabId) ||
      shownLayout.tabs.find(item => item.visible) || shownLayout.tabs[0];
    setActiveTabId(tab.id);
    if (!shownLayout.sections.some(section => section.key === selectedSectionKey &&
      section.visible && section.key.startsWith(`${tab.id}/`))) setActiveSectionKey('');
  }
  async function load() {
    setLoading(true); setError(''); setNotice('');
    try {
      const [next, scan] = await Promise.all([
        api.nativeStoreLayout(), api.scanStatus().catch(() => null),
      ]);
      if (scan) catalogRevisionRef.current = scan.catalogRevision;
      applyPublished(next);
    } catch (failure) { setError(failure instanceof Error ? failure.message : 'Could not load Store layout.'); }
    finally { setLoading(false); }
  }
  useEffect(() => { void load(); }, []);

  useEffect(() => {
    let mounted = true;
    let checking = false;
    async function refreshPublishedSnapshot() {
      const before = liveRef.current;
      if (document.visibilityState !== 'visible' || checking || !before.source ||
          !before.layout || before.busy || before.loading || before.draftView) return;
      checking = true;
      try {
        const [latest, scan] = await Promise.all([
          api.nativeStoreLayout(), api.scanStatus().catch(() => null),
        ]);
        if (!mounted) return;
        setSyncUnavailable(false);
        setLastCheckedAt(Date.now());
        const catalogChanged = !!scan && catalogRevisionRef.current !== null &&
          scan.catalogRevision !== catalogRevisionRef.current;
        if (scan) catalogRevisionRef.current = scan.catalogRevision;
        const current = liveRef.current;
        if (!current.source || !current.layout || current.busy ||
            current.loading || current.draftView) return;
        if (!catalogChanged &&
            publishedSnapshotKey(latest) === publishedSnapshotKey(current.source)) {
          setRemoteChanged(false);
          return;
        }
        if (JSON.stringify(current.layout) !==
            JSON.stringify(current.source.activeLayout || current.source.layout)) {
          const publishedLayoutChanged = latest.revision !== current.source.revision ||
            latest.activeSource !== current.source.activeSource ||
            latest.activeLayoutSource !== current.source.activeLayoutSource ||
            JSON.stringify(latest.activeLayout || latest.layout) !==
              JSON.stringify(current.source.activeLayout || current.source.layout);
          setRemoteChanged(publishedLayoutChanged);
          if (catalogChanged ||
              JSON.stringify(latest.products) !== JSON.stringify(current.source.products)) {
            setSource(previous => previous && { ...previous,
              products: latest.products, missingProductIds: latest.missingProductIds });
            setPreviewRequest(value => value + 1);
          }
          return;
        }
        applyPublished(latest);
      } catch {
        if (mounted) setSyncUnavailable(true);
      } finally { checking = false; }
    }
    function onVisibilityChange() {
      if (document.visibilityState === 'visible') void refreshPublishedSnapshot();
    }
    document.addEventListener('visibilitychange', onVisibilityChange);
    const timer = window.setInterval(() => void refreshPublishedSnapshot(), 30000);
    return () => {
      mounted = false;
      window.clearInterval(timer);
      document.removeEventListener('visibilitychange', onVisibilityChange);
    };
  }, []);

  const signature = layout ? JSON.stringify(layout) : '';
  useEffect(() => {
    if (!layout || !source || draftView) return;
    let current = true;
    setPreviewSignature('');
    setPreviewing(true);
    setPreviewError('');
    const timer = window.setTimeout(() => {
      void api.previewNativeStoreLayout(layout).then(result => {
        if (!current) return;
        setPreview(result.tabs);
        setPreviewSignature(signature);
      }).catch(failure => {
        if (!current) return;
        setPreviewError(failure instanceof Error ? failure.message :
          'Could not validate this draft against the live catalog.');
      }).finally(() => { if (current) setPreviewing(false); });
    }, 120);
    return () => { current = false; window.clearTimeout(timer); };
  }, [signature, source, previewRequest, draftView]);
  useEffect(() => { setProductSearch(''); setExcludeSearch(''); }, [activeTabId, activeSectionKey]);
  const dirty = !!source && signature !== JSON.stringify(source.activeLayout || source.layout);
  useUnsavedChanges(dirty);
  const tabs = layout?.tabs || [];
  const activeTab = tabs.find(tab => tab.id === activeTabId);
  const visibleTabs = tabs.filter(tab => tab.visible);
  const sections = layout?.sections.filter(section => section.key.startsWith(`${activeTabId}/`)) || [];
  const visibleSections = sections.filter(section => section.visible);
  const activeSection = sections.find(section => section.key === activeSectionKey) || visibleSections[0] || sections[0];
  const hidden = !activeTab?.visible || !activeSection?.visible;
  const products = source?.products || [];
  const productsById = useMemo(() => new Map(products.map(product => [product.id, product])), [products]);
  const placementProduct = productsById.get(placementProductId);
  const productOptions = useMemo(() => {
    const needle = productSearch.trim().toLowerCase();
    return needle ? products.filter(product =>
      productLabel(product).toLowerCase().includes(needle)) : products;
  }, [products, productSearch]);
  const excludeOptions = useMemo(() => {
    const needle = excludeSearch.trim().toLowerCase();
    return needle ? products.filter(product =>
      productLabel(product).toLowerCase().includes(needle)) : products;
  }, [products, excludeSearch]);
  const previewTab = preview?.find(tab => tab.id === activeTabId) || null;
  const previewSection = previewTab?.sections.find(section => section.key === activeSection?.key);
  const hasSeparateArtwork = !!activeSection &&
    !catalogOnlySections.has(activeSection.key);
  const hasHeadline = hasSeparateArtwork && !headinglessSections.has(activeSection.key);
  const separateHeadline = activeSection?.key.startsWith('SUBSCRIPTIONS/');
  const hasDescriptionSlot = !!activeSection &&
    descriptionSections.has(activeSection.key);
  // Hidden shelves are intentionally absent. Never replace a missing server
  // preview with a guessed selection or an arbitrary page of the catalog.
  const displayItems = previewSection?.items || [];
  const featured = previewSection?.featured;
  const previewArtwork = activeSection?.artworkMode === 'cover' ? featured?.coverUrl :
    activeSection?.artworkMode === 'hero' ? featured?.heroUrl :
    activeSection?.artworkMode === 'campaign' ? featured?.campaignUrl || featured?.heroUrl :
    featured?.campaignUrl || featured?.heroUrl || featured?.coverUrl;

  function editTab(id: string, patch: Partial<NativeStoreTab>) {
    setNotice('');
    setLayout(current => current && { ...current,
      tabs: current.tabs.map(tab => tab.id === id ? { ...tab, ...patch } : tab) });
  }
  function editSection(key: string, patch: Partial<NativeStoreSection>) {
    setNotice('');
    setLayout(current => current && { ...current,
      sections: current.sections.map(section => section.key === key ?
        { ...section, ...patch } : section) });
  }
  function togglePlacement(key: string, role: 'featured' | 'pinned' | 'hidden', id = placementProductId) {
    if (!id) return;
    setNotice('');
    setLayout(current => current && { ...current,
      sections: current.sections.map(section => {
        if (section.key !== key) return section;
        if (role === 'featured') return {
          ...section,
          featuredProductId: section.featuredProductId === id ? '' : id,
          excludedProductIds: section.excludedProductIds.filter(item => item !== id),
        };
        if (role === 'pinned') return {
          ...section,
          pinnedProductIds: section.pinnedProductIds.includes(id) ?
            section.pinnedProductIds.filter(item => item !== id) :
            [...section.pinnedProductIds, id],
          excludedProductIds: section.excludedProductIds.filter(item => item !== id),
        };
        return {
          ...section,
          excludedProductIds: section.excludedProductIds.includes(id) ?
            section.excludedProductIds.filter(item => item !== id) :
            [...section.excludedProductIds, id],
          pinnedProductIds: section.pinnedProductIds.filter(item => item !== id),
          featuredProductId: section.featuredProductId === id ? '' : section.featuredProductId,
        };
      }) });
  }
  function moveTab(id: string, direction: -1 | 1) {
    setNotice('');
    setLayout(current => current && { ...current,
      tabs: move(current.tabs, current.tabs.findIndex(tab => tab.id === id), direction) });
  }
  function dropTab(id: string) {
    if (dragging?.kind !== 'tab') return;
    setNotice('');
    setLayout(current => current && { ...current,
      tabs: moveTo(current.tabs, current.tabs.findIndex(tab => tab.id === dragging.id),
        current.tabs.findIndex(tab => tab.id === id)) });
    setDragging(null); setDropTarget('');
  }
  function moveSection(key: string, direction: -1 | 1) {
    setNotice('');
    setActiveSectionKey(key);
    setLayout(current => {
      if (!current) return current;
      const withinTab = current.sections.filter(section =>
        section.key.startsWith(`${activeTabId}/`));
      const moved = move(withinTab, withinTab.findIndex(section => section.key === key), direction);
      let index = 0;
      return { ...current, sections: current.sections.map(section =>
        section.key.startsWith(`${activeTabId}/`) ? moved[index++] : section) };
    });
  }
  function dropSection(key: string) {
    if (dragging?.kind !== 'section') return;
    setNotice(''); setActiveSectionKey(dragging.id);
    setLayout(current => {
      if (!current) return current;
      const withinTab = current.sections.filter(section =>
        section.key.startsWith(`${activeTabId}/`));
      const moved = moveTo(withinTab,
        withinTab.findIndex(section => section.key === dragging.id),
        withinTab.findIndex(section => section.key === key));
      let index = 0;
      return { ...current, sections: current.sections.map(section =>
        section.key.startsWith(`${activeTabId}/`) ? moved[index++] : section) };
    });
    setDragging(null); setDropTarget('');
  }
  function dropPin(id: string) {
    if (dragging?.kind !== 'pin' || !activeSection) return;
    editSection(activeSection.key, { pinnedProductIds: moveTo(activeSection.pinnedProductIds,
      activeSection.pinnedProductIds.indexOf(dragging.id),
      activeSection.pinnedProductIds.indexOf(id)) });
    setDragging(null); setDropTarget('');
  }
  function startDrag(event: DragEvent<HTMLElement>, kind: 'tab' | 'section' | 'pin', id: string) {
    event.dataTransfer.effectAllowed = 'move';
    event.dataTransfer.setData('text/plain', `${kind}:${id}`);
    setDragging({ kind, id });
  }
  function allowDrop(event: DragEvent<HTMLElement>, kind: 'tab' | 'section' | 'pin', id: string) {
    if (dragging?.kind !== kind || dragging.id === id) return;
    event.preventDefault();
    event.dataTransfer.dropEffect = 'move';
    setDropTarget(`${kind}:${id}`);
  }

  const locked = busy || loading;
  const canPublish = dirty && !locked && !remoteChanged && !previewing &&
    previewSignature === signature;
  async function publish() {
    if (!layout || !source || !canPublish) return;
    setBusy(true); setError(''); setNotice('');
    try {
      const saved = await api.updateNativeStoreLayout(source.revision, layout);
      applyPublished({ ...source, ...saved, activeLayout: saved.layout,
        activeLayoutSource: 'v1-published', activeSource: 'v1', missingProductIds: [] });
      try {
        const current = await api.nativeStoreLayout();
        applyPublished(current);
        if (current.revision !== saved.revision) {
          setError(`Published revision ${saved.revision}, but revision ${current.revision} is now active. Review the latest layout below.`);
        } else {
          setNotice(`Published revision ${saved.revision}. The Store will use it when it next loads the catalog.`);
        }
      } catch (failure) {
        setError(`Revision ${saved.revision} was saved. Reload to verify the published layout. ${failure instanceof Error ? failure.message : ''}`);
      }
    } catch (failure) {
      setError(failure instanceof ApiError && failure.status === 409 ?
        'Someone else published a layout. Your edits are still here. Reload the latest revision before editing again.' :
        failure instanceof Error ? failure.message : 'Could not publish layout. Your edits are still here.');
    }
    finally { setBusy(false); }
  }

  if (draftView) return <NativeStoreV2DraftEditor onBack={() => { setDraftView(false); void load(); }} />;
  if (loading && !layout) return <div className="inline-loading"><LoaderCircle className="spin" size={19} /> Loading native Store layout…</div>;
  if (!layout || !source) return <div className="alert">{error || 'Native Store layout is unavailable.'} <button onClick={() => void load()}>Retry</button></div>;
  return <div className="native-store-editor">
    <header className="surface-panel store-editor-bar">
      <div><div className="layout-title"><LayoutDashboard size={18} aria-hidden="true" /><h2>Store layout</h2>
          {dirty && <small className="layout-dirty">Unpublished changes</small>}</div>

        <small>{source.activeLayoutSource === 'v2-stock' ? 'Current Store uses a published flexible layout' :
          source.activeLayoutSource === 'v1-fallback' ? 'Current Store is using its compatibility layout' :
          'Current Store layout'} · compatibility revision {source.revision}{source.updatedAt ? ` · ${new Date(source.updatedAt).toLocaleString()}` : ''}</small>
      </div>
      <div className="store-editor-bar-actions">
        <button className="btn btn-soft btn-small" disabled={dirty || locked}
          title={dirty ? 'Publish or discard changes before opening the draft' : 'Edit a separate draft or restore a revision'}
          onClick={() => setDraftView(true)} data-focusable><Layers size={15} />Open flexible draft</button>
        {dirty && <button className="btn btn-soft btn-small" disabled={locked}
          onClick={() => { applyPublished(source); setError(''); setNotice('Discarded unpublished changes.'); }}>Discard changes</button>}
        <button className="btn btn-primary btn-small" onClick={() => void publish()} disabled={!canPublish} data-focusable>{busy ? <LoaderCircle className="spin" size={16} /> : <Save size={16} />} {busy ? 'Publishing…' : 'Publish layout'}</button>
      </div>
      <details className="store-layout-options"><summary>Layout options</summary>
        <div><button className="btn btn-soft btn-small" onClick={() => {
          if (!dirty || window.confirm('Discard your unpublished changes and reload the published layout?')) void load();
        }} disabled={locked} data-focusable><RefreshCw size={16} /> Reload</button>
        <button className="btn btn-soft btn-small" onClick={() => {
          if (dirty && !window.confirm('Replace your changes with the original Store layout?')) return;
          setLayout(source.defaults); setNotice('Original layout loaded as a draft.');
        }} disabled={locked} data-focusable><RotateCcw size={16} /> Original layout</button></div>
      </details>
    </header>
    <StoreEditorNavigation task={task} onChange={setTask} />
    {error && <div className="alert" role="alert">{error}</div>}
    {notice && <div className="native-store-notice" role="status"><Check size={16} />{notice}</div>}
    {remoteChanged && <div className="native-store-v2-stale" role="status">
      <span>The published Store layout changed while you were editing. Your draft is still visible here; reload to review the new layout before publishing.</span>
    </div>}
    {source.activeSource === 'v2' && <div className="native-store-v2-stale" role="status">
      <span>The preview starts from the layout currently sent to your PS5. Publishing changes here makes this edited layout active and replaces the published flexible layout.</span>
    </div>}
    {!!source.missingProductIds?.length && <div className="native-store-v2-stale" role="status">
      {source.missingProductIds.length} {source.missingProductIds.length === 1 ? 'package is' : 'packages are'} no longer in the catalog. The editor and Store omit those selections.
    </div>}
    {previewError && <div className="alert" role="alert">{previewError}{' '}
      <button className="btn btn-soft btn-small" disabled={locked} onClick={() => setPreviewRequest(n => n + 1)}>Retry preview</button>
    </div>}
    <StorePreviewWorkspace previewOnly={task === 'preview'} preview={<div className="surface-panel native-store-live-preview">
      <div className="native-store-heading"><h3><Monitor size={17} aria-hidden="true" />{activeTab?.label || 'Store'} preview</h3>
        <span role="status">{remoteChanged ? 'Backend changed · reload' :
          syncUnavailable ? 'Backend check unavailable' :
          previewing || previewSignature !== signature ? 'Updating preview…' :
          previewError ? 'Preview needs correction' : dirty ? 'Unpublished changes' : 'Published snapshot'}</span>
      </div>
      <details className="layout-preview-info">
        <summary>About this preview</summary>
        <p>Tabs, artwork, and games come from the backend. The focused card and slide are local to this browser.
          {activeTabId === 'BROWSE' && ' Browse uses a saved layout. Shelf order, positions, and card counts can differ on your PS5.'}</p>
        {lastCheckedAt && <small>Backend checked {new Date(lastCheckedAt).toLocaleTimeString()}</small>}
      </details>
      <StoreCanvas tabs={tabs} tab={activeTab} preview={previewTab}
        selectedSectionKey={activeSection?.key || ''}
        onTab={id => { setActiveTabId(id); setActiveSectionKey(''); }}
        onSection={selectSection} />
    </div>}>
    <div className="surface-panel native-store-tabs-panel layout-task-panel" hidden={task !== 'tabs'} inert={locked}>
      <div className="native-store-heading"><h3><Columns3 size={16} aria-hidden="true" />Store tabs</h3><span role="status">{loading ? 'Loading…' : busy ? 'Publishing…' :
        previewing ? 'Checking layout…' : previewError ? 'Fix the preview before publishing' :
          dirty ? 'Unpublished changes' : 'Current Store'}</span></div>
      <div className="native-store-order" aria-label="Store tab order">
        {tabs.map((tab, index) => <button key={tab.id} className={`${tab.visible ? '' : 'removed'} ${dropTarget === `tab:${tab.id}` ? 'drop-target' : ''}`}
          draggable={!locked} onDragStart={event => startDrag(event, 'tab', tab.id)}
          onDragOver={event => allowDrop(event, 'tab', tab.id)}
          onDrop={event => { event.preventDefault(); dropTab(tab.id); }}
          onDragEnd={() => { setDragging(null); setDropTarget(''); }}
          aria-label={`${tab.label}, drag to reorder tab`} aria-pressed={activeTabId === tab.id}
          onClick={() => { setActiveTabId(tab.id); setActiveSectionKey(''); }} data-focusable>
          <GripVertical size={15} aria-hidden="true" /> {tab.label || `Tab ${index + 1}`}{!tab.visible && <small>Hidden</small>}
        </button>)}
      </div>
      {activeTab && <div className="native-store-tab-tools">
        <label>Tab name<input value={activeTab.label} maxLength={40}
          onChange={event => editTab(activeTab.id, { label: event.target.value })} /></label>
        <button className="btn btn-soft btn-small" disabled={activeTab === tabs[0]}
          onClick={() => moveTab(activeTab.id, -1)}><ArrowLeft size={15} /> Move left</button>
        <button className="btn btn-soft btn-small" disabled={activeTab === tabs[tabs.length - 1]}
          onClick={() => moveTab(activeTab.id, 1)}>Move right <ArrowRight size={15} /></button>
        <button className="btn btn-soft btn-small" disabled={activeTab.visible && visibleTabs.length === 1}
          title={activeTab.visible && visibleTabs.length === 1 ? 'Keep at least one tab visible' : undefined}
          onClick={() => editTab(activeTab.id, { visible: !activeTab.visible })}>
          {activeTab.visible ? <><Trash2 size={15} /> Hide tab</> : <><RotateCcw size={15} /> Show tab</>}
        </button>
      </div>}
      <p className="native-store-help">Drag tabs to reorder them or use the arrow buttons. Keep at least one tab visible.</p>
    </div>
    <section className="surface-panel native-store-placements layout-task-panel" hidden={task !== 'placements'} inert={locked}>
      <div className="native-store-heading"><h3>Place a package across the Store</h3><span>Featured, pinned, or hidden in each existing section</span></div>
      <label className="native-store-placement-picker">Package
        <select value={placementProductId} onChange={event => setPlacementProductId(event.target.value)}>
          <option value="">Choose a package…</option>
          {products.map(product => <option key={product.id} value={product.id}>{productLabel(product)}</option>)}
        </select>
      </label>
      {placementProduct && <><p>Changes below are part of this layout draft. Pin order and automatic game rules can be adjusted in each section.</p>
        <div className="native-store-placement-list">{tabs.flatMap(tab => layout.sections.filter(section => section.key.startsWith(`${tab.id}/`)).map(section => {
          const featuredHere = section.featuredProductId === placementProduct.id;
          const pinnedHere = section.pinnedProductIds.includes(placementProduct.id);
          const hiddenHere = section.excludedProductIds.includes(placementProduct.id);
          const lastRequiredPin = pinnedHere && !section.includeNew && section.visible && tab.visible && section.pinnedProductIds.length === 1;
          return <div key={section.key} className="native-store-placement-row">
            <button className="native-store-placement-section" onClick={() => { setActiveTabId(tab.id); selectSection(section.key); }} title="Open section settings">
              <strong>{section.title}</strong><small>{tab.label}{!tab.visible || !section.visible ? ' · hidden' : ''}</small>
            </button>
            {!catalogOnlySections.has(section.key) && <button aria-pressed={featuredHere} onClick={() => togglePlacement(section.key, 'featured')}>Featured</button>}
            <button aria-pressed={pinnedHere} disabled={(pinnedHere && lastRequiredPin) || (!pinnedHere && section.pinnedProductIds.length >= 12)} onClick={() => togglePlacement(section.key, 'pinned')}>Pinned{pinnedHere ? ` #${section.pinnedProductIds.indexOf(placementProduct.id) + 1}` : ''}</button>
            <button aria-pressed={hiddenHere} disabled={!hiddenHere && (section.excludedProductIds.length >= 50 || lastRequiredPin)} onClick={() => togglePlacement(section.key, 'hidden')}>Hidden</button>
          </div>;
        }))}</div>
      </>}
    </section>
    <div className="layout-task-panel store-shelf-tool" hidden={task !== 'sections'} ref={workspaceRef}>
      <label className="store-tab-picker">Store tab<select value={activeTabId} onChange={event => {
        setActiveTabId(event.target.value); setActiveSectionKey('');
      }}>{tabs.map(tab => <option key={tab.id} value={tab.id}>{tab.label}</option>)}</select></label>
    <div className="native-store-workspace" inert={locked}>
      <div className="surface-panel native-store-section-list"><div className="native-store-heading"><h3><Layers size={16} aria-hidden="true" />Shelves &amp; banners</h3><span>{activeTab?.label}</span></div>
        {sections.map((section, index) => <div key={section.key}
          className={`native-store-section-row ${activeSection?.key === section.key ? 'selected' : ''} ${!section.visible ? 'removed' : ''} ${dropTarget === `section:${section.key}` ? 'drop-target' : ''}`}
          draggable={!locked} onDragStart={event => startDrag(event, 'section', section.key)}
          onDragOver={event => allowDrop(event, 'section', section.key)}
          onDrop={event => { event.preventDefault(); dropSection(section.key); }}
          onDragEnd={() => { setDragging(null); setDropTarget(''); }}>
          <GripVertical size={16} className="native-store-drag-handle" aria-hidden="true" />
          <button onClick={() => setActiveSectionKey(section.key)} aria-pressed={activeSection?.key === section.key} data-focusable>
            <strong>{section.title || 'Untitled'}</strong><small>{!section.visible ? 'Removed' : catalogOnlySections.has(section.key) ? 'Game list' : 'Featured content'}</small>
          </button>
          <button aria-label={`Move ${section.title} up`} disabled={index === 0} onClick={() => moveSection(section.key, -1)}><ArrowUp size={16} /></button>
          <button aria-label={`Move ${section.title} down`} disabled={index === sections.length - 1} onClick={() => moveSection(section.key, 1)}><ArrowDown size={16} /></button>
        </div>)}
      </div>
      {activeSection && <div className="surface-panel native-store-section-editor"><div className="native-store-heading"><h3>{activeSection.title}</h3>
        <button className="btn btn-soft btn-small"
          disabled={activeSection.visible && visibleSections.length === 1}
          title={activeSection.visible && visibleSections.length === 1 ? 'Keep at least one section in this tab' : undefined}
          onClick={() => { setActiveSectionKey(activeSection.key); editSection(activeSection.key, { visible: !activeSection.visible }); }}>
          {activeSection.visible ? <><Trash2 size={15} /> Hide section</> : <><RotateCcw size={15} /> Show section</>}
        </button></div>
        <div className="native-store-fields">
          <label>Section label<input value={activeSection.title} maxLength={80} onChange={event => editSection(activeSection.key, { title: event.target.value })} /></label>
          {headinglessSections.has(activeSection.key) && <small>This row shows images only. Its label helps you identify it in Admin.</small>}
          {hasSeparateArtwork ? <>
            <label>Featured package<select value={activeSection.featuredProductId} onChange={event => editSection(activeSection.key, { featuredProductId: event.target.value, excludedProductIds: activeSection.excludedProductIds.filter(id => id !== event.target.value) })}><option value="">Automatic selection</option>{products.map(product => <option key={product.id} value={product.id}>{productLabel(product)}</option>)}</select></label>
            {hasHeadline && <label>Banner headline<input value={activeSection.headline} maxLength={80} placeholder={separateHeadline ? 'Use the featured game title' : 'Use the section label'} onChange={event => editSection(activeSection.key, { headline: event.target.value })} /></label>}
            <label>Artwork for this section<select value={activeSection.artworkMode} onChange={event => editSection(activeSection.key, { artworkMode: event.target.value as NativeStoreSection['artworkMode'] })}><option value="auto">Best fit for each image slot</option><option value="campaign">Campaign artwork</option><option value="hero">Game background</option><option value="cover">Game cover</option></select></label>
          </> : <small>This section uses catalog cards. Choose games with the package controls below.</small>}
          {hasDescriptionSlot && <label>Banner description<textarea value={activeSection.summary} maxLength={280} rows={3} placeholder="Use the game description" onChange={event => editSection(activeSection.key, { summary: event.target.value })} /></label>}
          <h4>Game selection</h4>
          <label>Shelf source<select value={activeSection.pool} onChange={event => editSection(activeSection.key, { pool: event.target.value as NativeStoreSection['pool'] })}>{pools.map(pool => <option key={pool.value} value={pool.value}>{pool.label}</option>)}</select></label>
          <label>Shelf maximum<input type="number" min={1} max={100} value={activeSection.limit ?? ''} placeholder={activeSection.pool !== 'auto' || fullCatalogSections.has(activeSection.key) ? 'All matching packages' : 'Automatic'} onChange={event => editSection(activeSection.key, { limit: event.target.value === '' ? null : Number(event.target.value) })} /></label>
          <small>Leave blank for {fullCatalogSections.has(activeSection.key) ? 'all matching packages.' : 'the original shelf size.'} Enter 1–100 to set a maximum.</small>
          <label className="native-store-check"><input type="checkbox" role="switch" checked={activeSection.includeNew} onChange={event => editSection(activeSection.key, { includeNew: event.target.checked })} /> Fill remaining spaces automatically</label>
          <small>{activeSection.includeNew ? 'Pinned games appear first. Turn this off to show only your pinned games.' : 'Only pinned games appear. Pin at least one package.'}</small>
          <details className="shelf-game-options"><summary>Pinned games ({activeSection.pinnedProductIds.length})</summary>
          <div className="native-store-fields">
          <label>Find a package to pin<input value={productSearch} onChange={event => setProductSearch(event.target.value)} placeholder="Search the live catalog" /></label>
          <label>Add pinned package<select value="" disabled={activeSection.pinnedProductIds.length >= 12} onChange={event => { if (event.target.value && !activeSection.pinnedProductIds.includes(event.target.value)) editSection(activeSection.key, { pinnedProductIds: [...activeSection.pinnedProductIds, event.target.value], excludedProductIds: activeSection.excludedProductIds.filter(id => id !== event.target.value) }); }}><option value="">{activeSection.pinnedProductIds.length >= 12 ? '12 pinned packages maximum' : 'Choose a package…'}</option>{productOptions.filter(product => !activeSection.pinnedProductIds.includes(product.id)).map(product => <option key={product.id} value={product.id}>{productLabel(product)}</option>)}</select></label>
           {activeSection.pinnedProductIds.length > 0 && <div className="native-store-pins">{activeSection.pinnedProductIds.map((id, index) => <div key={id}
             className={dropTarget === `pin:${id}` ? 'drop-target' : ''}
             draggable={!locked} onDragStart={event => startDrag(event, 'pin', id)}
             onDragOver={event => allowDrop(event, 'pin', id)}
             onDrop={event => { event.preventDefault(); dropPin(id); }}
             onDragEnd={() => { setDragging(null); setDropTarget(''); }}>
             <GripVertical size={15} className="native-store-drag-handle" aria-hidden="true" />
             <span>{index + 1}. {productsById.get(id)?.name || 'Package removed from catalog'}</span><button aria-label="Move pin up" disabled={index === 0} onClick={() => editSection(activeSection.key, { pinnedProductIds: move(activeSection.pinnedProductIds, index, -1) })}><ArrowUp size={15} /></button><button aria-label="Move pin down" disabled={index === activeSection.pinnedProductIds.length - 1} onClick={() => editSection(activeSection.key, { pinnedProductIds: move(activeSection.pinnedProductIds, index, 1) })}><ArrowDown size={15} /></button><button onClick={() => editSection(activeSection.key, { pinnedProductIds: activeSection.pinnedProductIds.filter(item => item !== id) })}>Remove</button></div>)}</div>}
          </div></details>
          <details className="shelf-game-options"><summary>Hidden games ({activeSection.excludedProductIds.length})</summary>
          <div className="native-store-fields">
          <label>Find a package to hide from this section<input value={excludeSearch} onChange={event => setExcludeSearch(event.target.value)} placeholder="Search the live catalog" /></label>
          <label>Hide package from this section<select value="" disabled={activeSection.excludedProductIds.length >= 50} onChange={event => { if (event.target.value && !activeSection.excludedProductIds.includes(event.target.value)) editSection(activeSection.key, { excludedProductIds: [...activeSection.excludedProductIds, event.target.value] }); }}><option value="">{activeSection.excludedProductIds.length >= 50 ? '50 hidden packages maximum' : 'Choose a package…'}</option>{excludeOptions.filter(product => !activeSection.excludedProductIds.includes(product.id) && !activeSection.pinnedProductIds.includes(product.id) && product.id !== activeSection.featuredProductId).map(product => <option key={product.id} value={product.id}>{productLabel(product)}</option>)}</select></label>
          {activeSection.excludedProductIds.length > 0 && <div className="native-store-pins">{activeSection.excludedProductIds.map(id => <div key={id}><span>{productsById.get(id)?.name || 'Package removed from catalog'}</span><button onClick={() => editSection(activeSection.key, { excludedProductIds: activeSection.excludedProductIds.filter(item => item !== id) })}>Show again</button></div>)}</div>}
          </div></details>
        </div>
      </div>}
      <div className="surface-panel native-store-preview">
        <div className="native-store-heading"><h3><Monitor size={16} aria-hidden="true" />Content preview</h3>
          <span>{hidden ? 'Removed' : previewSection ? `${displayItems.length} packages` : previewError ? 'Needs correction' : 'Checking…'}</span>
        </div>
        {hidden ? <p className="native-store-help">Restore this {activeTab?.visible ? 'section' : 'tab'} to show it in the Store.</p> :
          previewError ? <p className="native-store-help">{previewError}</p> :
          activeSection && previewSection && <>
            {hasSeparateArtwork && <div className="native-store-preview-art" style={{ backgroundImage: previewArtwork ? `linear-gradient(90deg, #0a1020 2%, transparent), url("${previewArtwork}")` : undefined }}>
              {hasHeadline && <span>{activeSection.headline || (separateHeadline && featured?.name) || activeSection.title}</span>}
              {hasDescriptionSlot && <small>{activeSection.summary || featured?.description || 'Game description'}</small>}
            </div>}
            <div className="native-store-preview-meta"><strong>{activeSection.title}</strong>
              <span>{activeSection.pinnedProductIds.length} pinned · {activeSection.excludedProductIds.length} hidden</span>
            </div>
            {!displayItems.length && <p className="native-store-help">The Store hides this section until a game matches. Choose another source or pin a game to show it now.</p>}
            <div className="native-store-games" key={activeSection.key}>
              {displayItems.map((product, index) => {
                const pinned = activeSection.pinnedProductIds.includes(product.id);
                const lastPin = pinned && !activeSection.includeNew && activeSection.pinnedProductIds.length === 1;
                const art = product.coverUrl || product.tileUrl || product.heroUrl;
                return <div className="native-store-game" key={product.id}>
                  {art && <img src={art} loading="lazy" alt="" />}
                  <div><strong>{index + 1}. {product.name}</strong>
                    <small>{product.platforms.join('/')} · {product.kind}</small>
                    <div className="native-store-game-actions">
                      <button aria-pressed={pinned} disabled={lastPin || (!pinned && activeSection.pinnedProductIds.length >= 12)}
                        onClick={() => togglePlacement(activeSection.key, 'pinned', product.id)}>{pinned ? 'Unpin' : 'Pin'}</button>
                      <button disabled={lastPin || activeSection.excludedProductIds.length >= Math.min(50, products.length - 1)}
                        onClick={() => togglePlacement(activeSection.key, 'hidden', product.id)}>Hide</button>
                      {hasSeparateArtwork && <button aria-pressed={activeSection.featuredProductId === product.id}
                        onClick={() => togglePlacement(activeSection.key, 'featured', product.id)}>Feature</button>}
                    </div>
                  </div>
                </div>;
              })}
            </div>
          </>}
      </div>
    </div>
    </div>
    </StorePreviewWorkspace>
  </div>;
}
