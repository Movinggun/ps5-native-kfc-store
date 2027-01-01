import { useEffect, useMemo, useState } from 'react';
import { ArrowLeft, Columns3, Layers, Monitor, ArrowDown, ArrowUp, Plus, RefreshCw, RotateCcw, Save, Trash2 } from 'lucide-react';
import { useUnsavedChanges } from './drafts';
import StorePreviewWorkspace from './StorePreviewWorkspace';
import StoreEditorNavigation, { type EditorTask } from './StoreEditorNavigation';
import { api } from './api';
import NativeStoreV2LayoutMap from './NativeStoreV2LayoutMap';
import type { NativeStoreLayoutHistory, NativeStoreProduct,
  NativeStoreV2ActiveResponse, NativeStoreV2Draft, NativeStoreV2DraftResponse,
  NativeStoreV2Compatibility, NativeStoreV2PreviewTab, NativeStoreV2Section,
  NativeStoreV2Tab } from './api';

function nextId(prefix: string, used: string[]): string {
  for (let number = 1; number < 1000; number++) {
    const id = `${prefix}-${number}`;
    if (!used.includes(id)) return id;
  }
  throw new Error('Too many layout items');
}

function move<T>(items: T[], index: number, direction: -1 | 1): T[] {
  const target = index + direction;
  if (target < 0 || target >= items.length) return items;
  const next = [...items];
  [next[index], next[target]] = [next[target], next[index]];
  return next;
}

function newSection(type: NativeStoreV2Section['type'], ids: string[]): NativeStoreV2Section {
  return { id: nextId('custom-section', ids), type, title: `New ${type}`,
    headline: '', summary: '', visible: true,
    layout: { width: 'full', height: 'standard', columns: 4 },
    featuredProductId: '', artworkMode: 'auto', pool: 'auto',
    pinnedProductIds: [], excludedProductIds: [], includeNew: true,
    limit: null };
}

const sectionTypes: NativeStoreV2Section['type'][] =
  ['hero', 'banner', 'shelf', 'grid'];
const pools: NativeStoreV2Section['pool'][] =
  ['auto', 'all', 'base', 'ps5', 'ps4', 'update', 'dlc', 'extras'];

export default function NativeStoreV2DraftEditor({ onBack }: { onBack: () => void }) {
  const [task, setTask] = useState<EditorTask>('preview');
  const [source, setSource] = useState<NativeStoreV2DraftResponse | null>(null);
  const [draft, setDraft] = useState<NativeStoreV2Draft | null>(null);
  const [tabId, setTabId] = useState('');
  const [sectionId, setSectionId] = useState('');
  const [preview, setPreview] = useState<NativeStoreV2PreviewTab[] | null>(null);
  const [compatibility, setCompatibility] = useState<NativeStoreV2Compatibility | null>(null);
  const [v2TransportSupported, setV2TransportSupported] = useState<boolean | null>(null);
  const [previewSignature, setPreviewSignature] = useState('');
  const [checking, setChecking] = useState(false);
  const [saving, setSaving] = useState(false);
  const [publishing, setPublishing] = useState(false);
  const [preparingRestore, setPreparingRestore] = useState(false);
  const [restoring, setRestoring] = useState(false);
  const [publishingV2, setPublishingV2] = useState(false);
  const [restoringV2, setRestoringV2] = useState(false);
  const [restoreTarget, setRestoreTarget] = useState<{
    currentRevision: number; sourceRevision: number;
  } | null>(null);
  const [nativeRevision, setNativeRevision] = useState<number | null>(null);
  const [history, setHistory] = useState<NativeStoreLayoutHistory | null>(null);
  const [activeV2, setActiveV2] = useState<NativeStoreV2ActiveResponse | null>(null);
  const [v2History, setV2History] = useState<NativeStoreLayoutHistory | null>(null);
  const [v2RestoreRevision, setV2RestoreRevision] = useState<number | null>(null);
  const [v2RestoreTarget, setV2RestoreTarget] = useState<{
    currentRevision: number; sourceRevision: number;
  } | null>(null);
  const [error, setError] = useState('');
  const [notice, setNotice] = useState('');
  const [productSearch, setProductSearch] = useState('');

  async function load() {
    setError(''); setNotice('');
    try {
      const [result, native, currentHistory, publishedV2, currentV2History] = await Promise.all([
        api.nativeStoreV2Draft(), api.nativeStoreLayout(),
        api.nativeStoreLayoutHistory(), api.nativeStoreV2Active(),
        api.nativeStoreV2ActiveHistory(),
      ]);
      setSource(result); setDraft(result.layout);
      setNativeRevision(native.revision);
      setHistory(currentHistory); setRestoreTarget(null);
      setActiveV2(publishedV2); setV2History(currentV2History);
      setV2RestoreRevision(currentV2History.items[0]?.revision ?? null);
      setV2RestoreTarget(null);
      setTabId(current => result.layout.tabs.some(tab => tab.id === current) ?
        current : result.layout.tabs[0].id);
      setPreview(null); setCompatibility(null); setV2TransportSupported(null);
      setPreviewSignature('');
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : 'Could not load layout draft.');
    }
  }
  useEffect(() => { void load(); }, []);

  const signature = draft ? JSON.stringify(draft) : '';
  useEffect(() => {
    if (!draft || !source) return;
    let active = true;
    setChecking(true); setPreview(null); setCompatibility(null);
    setV2TransportSupported(null); setPreviewSignature('');
    const timer = window.setTimeout(() => {
      void api.previewNativeStoreV2Draft(draft).then(result => {
        if (!active) return;
        setPreview(result.tabs); setCompatibility(result.nativeCompatibility);
        setV2TransportSupported(result.v2TransportSupported);
        setPreviewSignature(signature);
        setError('');
      }).catch(failure => {
        if (active) setError(failure instanceof Error ? failure.message :
          'This draft could not be validated.');
      }).finally(() => { if (active) setChecking(false); });
    }, 400);
    return () => { active = false; window.clearTimeout(timer); };
  }, [signature, source]);

  const selectedTab = draft?.tabs.find(tab => tab.id === tabId) || draft?.tabs[0];
  const selectedSection = selectedTab?.sections.find(section =>
    section.id === sectionId) || selectedTab?.sections[0];
  const products = source?.products || [];
  const productById = useMemo(() => new Map(products.map(item => [item.id, item])),
    [products]);
  const knownProductIds = new Set(products.map(product => product.id));
  const missingDraftIds = [...new Set(draft?.tabs.flatMap(tab =>
    tab.sections.flatMap(section => [section.featuredProductId,
      ...section.pinnedProductIds, ...section.excludedProductIds]))
    .filter(id => id && !knownProductIds.has(id)) || [])];
  const sectionCount = draft?.tabs.reduce((count, tab) =>
    count + tab.sections.length, 0) || 0;
  const matches = useMemo(() => {
    const needle = productSearch.trim().toLowerCase();
    return products.filter(product => !needle ||
      `${product.name} ${product.kind} ${product.platforms.join(' ')}`
        .toLowerCase().includes(needle));
  }, [products, productSearch]);
  const previewTab = previewSignature === signature ? preview?.find(tab =>
    tab.id === selectedTab?.id) : undefined;
  const previewSection = previewTab?.sections.find(section =>
    section.id === selectedSection?.id);
  const dirty = !!source && signature !== JSON.stringify(source.layout);
  useUnsavedChanges(dirty);
  const compatibilityCurrent = previewSignature === signature ? compatibility : null;
  const busy = saving || publishing || preparingRestore || restoring ||
    publishingV2 || restoringV2;
  const canPublish = !dirty && !checking && !busy &&
    nativeRevision !== null &&
    compatibilityCurrent?.supported === true;
  const canPublishV2 = !dirty && !checking && !busy &&
    activeV2 !== null && previewSignature === signature &&
    v2TransportSupported === true && compatibilityCurrent?.supported === true;
  const previousRevision = history &&
    history.items.some(item => item.revision === history.currentRevision - 1) ?
    history.currentRevision - 1 : null;

  function editTab(id: string, change: (tab: NativeStoreV2Tab) => NativeStoreV2Tab) {
    setDraft(current => current && { ...current,
      tabs: current.tabs.map(tab => tab.id === id ? change(tab) : tab) });
    setNotice('');
  }
  function editSection(patch: Partial<NativeStoreV2Section>) {
    if (!selectedTab || !selectedSection) return;
    editTab(selectedTab.id, tab => ({ ...tab,
      sections: tab.sections.map(section => section.id === selectedSection.id ?
        { ...section, ...patch } : section) }));
  }
  function addTab() {
    if (!draft || draft.tabs.length >= 12 || sectionCount >= 96) return;
    const id = nextId('tab', draft.tabs.map(tab => tab.id));
    setDraft({ ...draft, tabs: [...draft.tabs, { id, label: 'New tab',
      visible: true, sections: [newSection('shelf', [])] }] });
    setTabId(id); setSectionId(''); setNotice('');
  }
  function addSection(type: NativeStoreV2Section['type']) {
    if (!selectedTab || selectedTab.sections.length >= 20 ||
      sectionCount >= 96) return;
    const section = newSection(type, selectedTab.sections.map(item => item.id));
    editTab(selectedTab.id, tab => ({ ...tab,
      sections: [...tab.sections, section] }));
    setSectionId(section.id);
  }
  function removeTab(id: string) {
    if (!draft || draft.tabs.length <= 1) return;
    const tabs = draft.tabs.filter(tab => tab.id !== id);
    setDraft({ ...draft, tabs });
    if (tabId === id) { setTabId(tabs[0].id); setSectionId(''); }
    setNotice('');
  }
  function removeSection(id: string) {
    if (!selectedTab || selectedTab.sections.length <= 1) return;
    const sections = selectedTab.sections.filter(section => section.id !== id);
    editTab(selectedTab.id, tab => ({ ...tab, sections }));
    if (sectionId === id) setSectionId(sections[0].id);
  }
  function selectProduct(value: string, role: 'featured' | 'pin' | 'hide') {
    if (!selectedSection || !value) return;
    if (role === 'featured') editSection({ featuredProductId: value,
      excludedProductIds: selectedSection.excludedProductIds.filter(id => id !== value) });
    if (role === 'pin' && !selectedSection.pinnedProductIds.includes(value))
      editSection({ pinnedProductIds: [...selectedSection.pinnedProductIds, value],
        excludedProductIds: selectedSection.excludedProductIds.filter(id => id !== value) });
    if (role === 'hide' && !selectedSection.excludedProductIds.includes(value))
      editSection({ excludedProductIds: [...selectedSection.excludedProductIds, value],
        pinnedProductIds: selectedSection.pinnedProductIds.filter(id => id !== value),
        featuredProductId: selectedSection.featuredProductId === value ? '' :
          selectedSection.featuredProductId });
  }
  function repairMissingProducts() {
    setDraft(current => current && { ...current, tabs: current.tabs.map(tab =>
      ({ ...tab, sections: tab.sections.map(section => {
        const pinnedProductIds = section.pinnedProductIds.filter(id =>
          knownProductIds.has(id));
        return { ...section,
          featuredProductId: knownProductIds.has(section.featuredProductId) ?
            section.featuredProductId : '',
          pinnedProductIds,
          excludedProductIds: section.excludedProductIds.filter(id =>
            knownProductIds.has(id)),
          includeNew: section.includeNew || pinnedProductIds.length === 0 };
      }) })) });
    setNotice('Removed games no longer in the catalog. Review and save the draft.');
  }
  async function save() {
    if (!source || !draft || checking || busy ||
      previewSignature !== signature) return;
    setSaving(true); setError('');
    try {
      const saved = await api.saveNativeStoreV2Draft(source.revision, draft);
      setSource({ ...source, ...saved }); setDraft(saved.layout);
      setNotice('Draft saved. It is not sent to the console yet.');
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : 'Could not save layout draft.');
    } finally { setSaving(false); }
  }

  async function refreshAfterNativeWrite() {
    const [freshDraft, freshNative, freshHistory, publishedV2,
      currentV2History] = await Promise.all([
      api.nativeStoreV2Draft(), api.nativeStoreLayout(),
      api.nativeStoreLayoutHistory(), api.nativeStoreV2Active(),
      api.nativeStoreV2ActiveHistory(),
    ]);
    setSource(freshDraft); setDraft(freshDraft.layout);
    setNativeRevision(freshNative.revision); setHistory(freshHistory);
    setActiveV2(publishedV2); setV2History(currentV2History);
    setV2RestoreRevision(currentV2History.items[0]?.revision ?? null);
    setRestoreTarget(null);
    return { draftRevision: freshDraft.revision,
      nativeRevision: freshNative.revision };
  }

  async function refreshAfterV2Write() {
    const [publishedV2, currentHistory] = await Promise.all([
      api.nativeStoreV2Active(), api.nativeStoreV2ActiveHistory(),
    ]);
    setActiveV2(publishedV2); setV2History(currentHistory);
    setV2RestoreRevision(currentHistory.items[0]?.revision ?? null);
    setV2RestoreTarget(null);
  }

  async function publishV2() {
    if (!source || !canPublishV2 || !activeV2) return;
    setPublishingV2(true); setError(''); setNotice('');
    let publishedRevision: number | null = null;
    try {
      const saved = await api.publishNativeStoreV2Active(source.revision,
        activeV2.revision);
      publishedRevision = saved.revision;
      await refreshAfterV2Write();
      setNotice(`Published flexible layout revision ${saved.revision}. The Store will use it when it next loads the catalog.`);
    } catch (failure) {
      const message = failure instanceof Error ? failure.message : 'Unknown error.';
      if (publishedRevision !== null) {
        setNotice(`Published flexible layout revision ${publishedRevision}.`);
        setError(`Published, but could not refresh v2 history: ${message}`);
      } else {
        setError(`Could not publish flexible layout: ${message}`);
      }
    } finally { setPublishingV2(false); }
  }

  async function prepareV2Restore() {
    if (dirty || busy || v2RestoreRevision === null) return;
    setError(''); setNotice(''); setV2RestoreTarget(null);
    try {
      const current = await api.nativeStoreV2ActiveHistory();
      setV2History(current);
      if (!current.items.some(item => item.revision === v2RestoreRevision)) {
        setError('That flexible layout revision is no longer in the history.');
        return;
      }
      setV2RestoreTarget({ currentRevision: current.currentRevision,
        sourceRevision: v2RestoreRevision });
    } catch (failure) {
      setError(failure instanceof Error ? failure.message :
        'Could not check flexible layout history.');
    }
  }

  async function restoreV2() {
    if (!v2RestoreTarget || dirty || busy) return;
    setRestoringV2(true); setError(''); setNotice('');
    let restoredRevision: number | null = null;
    try {
      const current = await api.nativeStoreV2ActiveHistory();
      setV2History(current);
      if (current.currentRevision !== v2RestoreTarget.currentRevision ||
          !current.items.some(item => item.revision ===
            v2RestoreTarget.sourceRevision)) {
        setV2RestoreTarget(null);
        setError('The flexible layout changed. Review its latest revision before restoring.');
        return;
      }
      const saved = await api.rollbackNativeStoreV2Active(current.currentRevision,
        v2RestoreTarget.sourceRevision);
      restoredRevision = saved.revision;
      await refreshAfterV2Write();
      setNotice(`Restored flexible layout revision ${v2RestoreTarget.sourceRevision} as revision ${saved.revision}. The Store will use it when it next loads the catalog.`);
    } catch (failure) {
      const message = failure instanceof Error ? failure.message : 'Unknown error.';
      if (restoredRevision !== null) {
        setNotice(`Restored flexible layout as revision ${restoredRevision}.`);
        setError(`Restored, but could not refresh v2 history: ${message}`);
      } else {
        setError(`Could not restore flexible layout: ${message}`);
      }
    } finally { setRestoringV2(false); }
  }

  async function publish() {
    if (!source || !draft || !canPublish) return;
    setPublishing(true); setError(''); setNotice('');
    let publishedRevision: number | null = null;
    try {
      // Use the revision shown when the draft was loaded. A concurrent v1 edit
      // must produce a conflict instead of being silently replaced.
      const saved = await api.publishNativeStoreV2Draft(source.revision,
        nativeRevision!);
      publishedRevision = saved.revision;
      setNativeRevision(saved.revision);
      const fresh = await refreshAfterNativeWrite();
      setNotice(`Published draft revision ${fresh.draftRevision} as native Store revision ${saved.revision}. The Store will use it on its next load or refresh.`);
    } catch (failure) {
      const message = failure instanceof Error ? failure.message : 'Unknown error.';
      if (publishedRevision !== null) {
        setNotice(`Published as native Store revision ${publishedRevision}.`);
        setError(`Published, but could not refresh the layout revisions: ${message}`);
      } else {
        setError(`Could not publish draft: ${message}`);
      }
    } finally { setPublishing(false); }
  }

  async function prepareRestore() {
    if (dirty || busy) return;
    setPreparingRestore(true); setError(''); setNotice('');
    setRestoreTarget(null);
    try {
      const current = await api.nativeStoreLayoutHistory();
      setHistory(current);
      const sourceRevision = current.currentRevision - 1;
      if (!current.items.some(item => item.revision === sourceRevision)) {
        setError('No previous native Store layout revision is available to restore.');
        return;
      }
      setRestoreTarget({ currentRevision: current.currentRevision,
        sourceRevision });
    } catch (failure) {
      setError(failure instanceof Error ? failure.message :
        'Could not check native Store layout history.');
    } finally { setPreparingRestore(false); }
  }

  async function restorePrevious() {
    if (!restoreTarget || dirty || busy) return;
    setRestoring(true); setError(''); setNotice('');
    let restoredRevision: number | null = null;
    try {
      // A changed active revision invalidates the visible confirmation.
      const current = await api.nativeStoreLayoutHistory();
      setHistory(current);
      if (current.currentRevision !== restoreTarget.currentRevision ||
          !current.items.some(item =>
            item.revision === restoreTarget.sourceRevision)) {
        setRestoreTarget(null);
        setError('The native Store layout changed. Review its latest revision before restoring.');
        return;
      }
      const saved = await api.rollbackNativeStoreLayout(current.currentRevision,
        restoreTarget.sourceRevision);
      restoredRevision = saved.revision;
      setNativeRevision(saved.revision); setRestoreTarget(null);
      await refreshAfterNativeWrite();
      setNotice(`Restored layout revision ${restoreTarget.sourceRevision} as native Store revision ${saved.revision}. The Store will use it on its next load or refresh.`);
    } catch (failure) {
      const message = failure instanceof Error ? failure.message : 'Unknown error.';
      if (restoredRevision !== null) {
        setNotice(`Restored as native Store revision ${restoredRevision}.`);
        setError(`Restored, but could not refresh the layout revisions: ${message}`);
      } else {
        setError(`Could not restore the previous layout: ${message}`);
      }
    } finally { setRestoring(false); }
  }

  if (!draft || !source) return <div className="native-store-v2"><button className="btn btn-soft" onClick={onBack}>Current Store layout</button><div className="alert">{error || 'Loading flexible layout draft…'}</div><button onClick={() => void load()}>Retry</button></div>;
  return <div className="native-store-v2">
    <header className="surface-panel store-editor-bar">
      <div>
        <div className="layout-title"><Layers size={18} aria-hidden="true" /><h2>Flexible layout draft</h2>
          {dirty && <small className="layout-dirty">Unsaved changes</small>}</div>
        <p>Save your draft to keep editing later. Publishing replaces the current Store layout. Layouts outside the five original tabs can stay as drafts.</p>
        <small>Draft revision {source.revision}{nativeRevision !== null ? ` · current Store revision ${nativeRevision}` : ''}{activeV2 ? ` · flexible layout revision ${activeV2.revision}` : ''}</small>
      </div>
      <div className="store-editor-bar-actions">
        <button className="btn btn-soft btn-small" onClick={() => {
          if (!dirty || window.confirm('Discard unsaved draft edits and return to the current Store layout?')) onBack();
        }} disabled={busy}><ArrowLeft size={15} />Current Store layout</button>
        <button className="btn btn-soft btn-small" onClick={() => void load()} disabled={dirty || busy}><RefreshCw size={16} /> Reload revisions</button>
        <button className="btn btn-soft btn-small" onClick={() => { setDraft(source.layout); setNotice('Unsaved draft changes discarded.'); }} disabled={!dirty || busy}>Discard changes</button>
        <button className="btn btn-soft btn-small" disabled={!dirty || checking || busy || previewSignature !== signature} onClick={() => void save()}><Save size={16} /> Save draft</button>
        <button className="btn btn-primary btn-small" disabled={!canPublish} onClick={() => void publish()}>Publish to current Store</button>
      </div>
    </header>
    <StoreEditorNavigation flexible task={task} onChange={setTask} />
    {error && <div className="alert" role="alert">{error}</div>}
    {notice && <div className="native-store-notice" role="status">{notice}</div>}
    {missingDraftIds.length > 0 && <div className="native-store-v2-stale" role="status">
      <span>{missingDraftIds.length} game{missingDraftIds.length === 1 ? '' : 's'} in this draft {missingDraftIds.length === 1 ? 'is' : 'are'} no longer in the live catalog. Remove the stale references before publishing.</span>
      <button className="btn btn-soft btn-small" disabled={busy} onClick={repairMissingProducts}>Remove missing games from draft</button>
    </div>}
    {restoreTarget && <div className="native-store-v2-restore" role="group" aria-label="Confirm native Store layout restore">
      <div><strong>Restore native Store layout revision {restoreTarget.sourceRevision}?</strong>
        <p>This replaces current revision {restoreTarget.currentRevision} with a new published revision. The flexible draft is kept.</p></div>
      <div className="native-store-v2-restore-actions">
        <button className="btn btn-soft btn-small" disabled={restoring} onClick={() => setRestoreTarget(null)}>Cancel</button>
        <button className="btn btn-primary btn-small" disabled={dirty || busy} onClick={() => void restorePrevious()}>Confirm restore revision {restoreTarget.sourceRevision}</button>
      </div>
    </div>}
    <div className={`native-store-v2-compatibility ${compatibilityCurrent?.supported ? 'supported' : 'unsupported'}`} role="status">
      <strong>{checking ? 'Checking native Store compatibility…' :
        dirty ? 'Save this draft before publishing' :
          compatibilityCurrent?.supported ? 'Ready to publish to the native Store' :
            'Draft only — cannot publish to the current native Store'}</strong>
      <span>{compatibilityCurrent?.supported ?
        'Publishing replaces the active native Store layout at its current revision. Game lists continue to use live server data.' :
        compatibilityCurrent?.reason ||
          'The server is checking whether this layout fits the current PS5 Store slots.'}</span>
    </div>
    {(task === 'preview' || task === 'sections') && <label className="store-tab-picker">Draft tab
      <select value={selectedTab?.id || ''} onChange={event => { setTabId(event.target.value); setSectionId(''); }}>
        {draft.tabs.map(tab => <option key={tab.id} value={tab.id}>{tab.label}</option>)}
      </select></label>}
    <StorePreviewWorkspace previewOnly={task === 'preview'} preview={
      <NativeStoreV2LayoutMap tab={selectedTab} preview={previewTab} selectedSectionId={selectedSection?.id}
        onSelect={id => { setSectionId(id); setTask('sections'); }} />}>
    <section className="surface-panel native-store-placements layout-task-panel" hidden={task !== 'history'}>
      <div className="native-store-heading"><h3>Revision history</h3></div>
        <button className="btn btn-soft btn-small" disabled={dirty || busy || previousRevision === null} onClick={() => void prepareRestore()}><RotateCcw size={16} /> Restore previous v1 revision</button>
      <div className="native-store-v2-publish">
      <div>
        <h3>Publish a compatible layout</h3>
        <p>Publishing applies this layout to the current Store while keeping its original screen geometry and artwork. Each tab and section must fit an existing Store slot.</p>
        <small>Active v2 revision {activeV2?.revision ?? 'loading'} · {activeV2?.layout.tabs.length ?? 0} tabs · {activeV2?.layout.tabs.reduce((count, tab) => count + tab.sections.length, 0) ?? 0} sections</small>
        {!!activeV2?.missingProductIds?.length && <p className="native-store-v2-stale-copy">The published layout references {activeV2.missingProductIds.length} removed game{activeV2.missingProductIds.length === 1 ? '' : 's'}. Console views use current catalog games automatically; edit and republish to clean up the saved layout.</p>}
        <div className={`native-store-v2-compatibility ${canPublishV2 ? 'supported' : 'unsupported'}`} role="status">
          <strong>{checking ? 'Checking Store compatibility…' : dirty ? 'Save the draft before publishing' : canPublishV2 ? 'Ready to publish to the Store' : 'Layout needs correction'}</strong>
          <span>{compatibilityCurrent?.reason || (v2TransportSupported === false ? 'The layout plus live catalog exceeds the console transport limit.' : 'Game lists and section previews use live server catalog data.')}</span>
        </div>
      </div>
      <div className="native-store-v2-publish-actions">
        <button className="btn btn-soft btn-small" disabled={!canPublishV2} onClick={() => void publishV2()}>Publish to current Store</button>
        <label>History revision
          <select aria-label="Flexible layout history revision" value={v2RestoreRevision ?? ''} disabled={dirty || busy || !v2History?.items.length} onChange={event => setV2RestoreRevision(Number(event.target.value))}>
            {v2History?.items.map(item => <option key={item.revision} value={item.revision}>Revision {item.revision}</option>)}
          </select>
        </label>
        <button className="btn btn-soft btn-small" disabled={dirty || busy || v2RestoreRevision === null} onClick={() => void prepareV2Restore()}><RotateCcw size={16} /> Restore selected v2 revision</button>
      </div>
      </div>
    </section>
    {v2RestoreTarget && <div className="native-store-v2-restore" role="group" aria-label="Confirm flexible layout restore">
      <div><strong>Restore flexible layout revision {v2RestoreTarget.sourceRevision}?</strong>
        <p>This publishes a new v2 revision. It leaves the current v1 Store layout and your draft unchanged.</p></div>
      <div className="native-store-v2-restore-actions">
        <button className="btn btn-soft btn-small" disabled={restoringV2} onClick={() => setV2RestoreTarget(null)}>Cancel</button>
        <button className="btn btn-primary btn-small" disabled={busy} onClick={() => void restoreV2()}>Confirm v2 restore</button>
      </div>
    </div>}
    <section className="surface-panel layout-task-panel" hidden={task !== 'tabs'} inert={busy}>
      <div className="native-store-heading"><h3><Columns3 size={16} aria-hidden="true" />Draft tabs</h3>
        <button className="btn btn-soft btn-small" disabled={draft.tabs.length >= 12 || sectionCount >= 96}
          onClick={addTab}><Plus size={15} />Add tab</button>
      </div>
      <div className="native-store-order" aria-label="Draft tab order">
        {draft.tabs.map(tab => <button key={tab.id} aria-pressed={selectedTab?.id === tab.id}
          onClick={() => { setTabId(tab.id); setSectionId(''); }}>
          {tab.label || 'Untitled tab'}{!tab.visible && <small>Hidden</small>}
        </button>)}
      </div>
      {selectedTab && <div className="native-store-tab-tools">
        <label>Tab name<input value={selectedTab.label} maxLength={40}
          onChange={event => editTab(selectedTab.id, current => ({ ...current, label: event.target.value }))} /></label>
        <label className="draft-tab-visibility"><input type="checkbox" role="switch" checked={selectedTab.visible}
          onChange={event => editTab(selectedTab.id, current => ({ ...current, visible: event.target.checked }))} />Show tab</label>
        {([-1, 1] as const).map(direction => {
          const index = draft.tabs.indexOf(selectedTab);
          const target = index + direction;
          return <button key={direction} className="btn btn-soft btn-small" disabled={target < 0 || target >= draft.tabs.length}
            onClick={() => setDraft({ ...draft, tabs: move(draft.tabs, index, direction) })}>
            Move {direction < 0 ? 'left' : 'right'}
          </button>;
        })}
        <button className="btn btn-soft btn-small" disabled={draft.tabs.length === 1}
          onClick={() => removeTab(selectedTab.id)}><Trash2 size={14} />Remove tab</button>
      </div>}
    </section>
    <div className="native-store-workspace layout-task-panel" hidden={task !== 'sections'} inert={busy}>
      <div className="surface-panel native-store-section-list"><div className="native-store-heading"><h3><Layers size={16} aria-hidden="true" />Sections</h3><span>{selectedTab?.label}</span></div>{selectedTab?.sections.map((section, index) => <div key={section.id} className={`native-store-section-row ${selectedSection?.id === section.id ? 'selected' : ''}`}><button onClick={() => setSectionId(section.id)}><strong>{section.title}</strong><small>{section.type} · {section.layout.width}</small></button><button aria-label={`Move ${section.title} up`} disabled={index === 0} onClick={() => editTab(selectedTab.id, tab => ({ ...tab, sections: move(tab.sections, index, -1) }))}><ArrowUp size={15} /></button><button aria-label={`Move ${section.title} down`} disabled={index === selectedTab.sections.length - 1} onClick={() => editTab(selectedTab.id, tab => ({ ...tab, sections: move(tab.sections, index, 1) }))}><ArrowDown size={15} /></button><button aria-label={`Remove ${section.title}`} disabled={selectedTab.sections.length === 1} onClick={() => removeSection(section.id)}><Trash2 size={15} /></button></div>)}<div className="native-store-v2-add">{sectionTypes.map(type => <button key={type} disabled={!selectedTab || selectedTab.sections.length >= 20 || sectionCount >= 96} onClick={() => addSection(type)}><Plus size={14} /> {type}</button>)}</div></div>
      {selectedSection && <div className="surface-panel native-store-section-editor"><div className="native-store-heading"><h3>{selectedSection.title}</h3><span>{selectedTab?.id}/{selectedSection.id}</span></div><div className="native-store-fields"><label>Section title<input value={selectedSection.title} maxLength={80} onChange={event => editSection({ title: event.target.value })} /></label><label>Banner headline<input value={selectedSection.headline} maxLength={80} placeholder="Use the game title" onChange={event => editSection({ headline: event.target.value })} /></label><label className="native-store-check"><input type="checkbox" role="switch" checked={selectedSection.visible} onChange={event => editSection({ visible: event.target.checked })} /> Show section</label><details className="shelf-game-options"><summary>Section size and layout</summary>
          <div className="native-store-fields"><label>Type<select value={selectedSection.type} onChange={event => editSection({ type: event.target.value as NativeStoreV2Section['type'] })}>{sectionTypes.map(type => <option key={type}>{type}</option>)}</select></label><label>Width<select value={selectedSection.layout.width} onChange={event => editSection({ layout: { ...selectedSection.layout, width: event.target.value as NativeStoreV2Section['layout']['width'] } })}><option value="full">Full width</option><option value="half">Half width</option><option value="third">One third</option></select></label><label>Height<select value={selectedSection.layout.height} onChange={event => editSection({ layout: { ...selectedSection.layout, height: event.target.value as NativeStoreV2Section['layout']['height'] } })}><option value="compact">Compact</option><option value="standard">Standard</option><option value="tall">Tall</option></select></label><label>Grid columns<input type="number" min={2} max={6} value={selectedSection.layout.columns} onChange={event => editSection({ layout: { ...selectedSection.layout, columns: Number(event.target.value) } })} /></label></div></details><label>Description<textarea value={selectedSection.summary} maxLength={280} rows={3} onChange={event => editSection({ summary: event.target.value })} /></label><label>Artwork<select value={selectedSection.artworkMode} onChange={event => editSection({ artworkMode: event.target.value as NativeStoreV2Section['artworkMode'] })}><option value="auto">Best fit</option><option value="campaign">Campaign art</option><option value="hero">Background art</option><option value="cover">Cover</option></select></label><label>Shelf source<select value={selectedSection.pool} onChange={event => editSection({ pool: event.target.value as NativeStoreV2Section['pool'] })}>{pools.map(pool => <option key={pool}>{pool}</option>)}</select></label><label>Maximum games<input type="number" min={1} max={100} placeholder="Template default" value={selectedSection.limit ?? ''} onChange={event => editSection({ limit: event.target.value ? Number(event.target.value) : null })} /></label><label className="native-store-check"><input type="checkbox" role="switch" checked={selectedSection.includeNew} onChange={event => editSection({ includeNew: event.target.checked })} /> Include new matching games automatically</label><details className="shelf-game-options"><summary>Featured, pinned and hidden games</summary>
          <div className="native-store-fields"><label>Find a game<input value={productSearch} onChange={event => setProductSearch(event.target.value)} placeholder="Search live catalog" /></label><label>Featured game<select value={selectedSection.featuredProductId} onChange={event => editSection({ featuredProductId: event.target.value, excludedProductIds: selectedSection.excludedProductIds.filter(id => id !== event.target.value) })}><option value="">First selected game</option>{products.map(product => <option key={product.id} value={product.id}>{product.name}</option>)}</select></label><label>Pin game<select value="" disabled={selectedSection.pinnedProductIds.length >= 12} onChange={event => selectProduct(event.target.value, 'pin')}><option value="">Choose a game…</option>{matches.filter(product => !selectedSection.pinnedProductIds.includes(product.id)).map(product => <option key={product.id} value={product.id}>{product.name}</option>)}</select></label>{selectedSection.pinnedProductIds.length > 0 && <div className="native-store-pins">{selectedSection.pinnedProductIds.map((id, index) => <div key={id}><span>{index + 1}. {productById.get(id)?.name || id}</span><button aria-label="Move pin up" disabled={index === 0} onClick={() => editSection({ pinnedProductIds: move(selectedSection.pinnedProductIds, index, -1) })}><ArrowUp size={14} /></button><button aria-label="Move pin down" disabled={index === selectedSection.pinnedProductIds.length - 1} onClick={() => editSection({ pinnedProductIds: move(selectedSection.pinnedProductIds, index, 1) })}><ArrowDown size={14} /></button><button onClick={() => editSection({ pinnedProductIds: selectedSection.pinnedProductIds.filter(item => item !== id) })}>Remove</button></div>)}</div>}<label>Hide game<select value="" disabled={selectedSection.excludedProductIds.length >= 50} onChange={event => selectProduct(event.target.value, 'hide')}><option value="">Choose a game…</option>{matches.filter(product => !selectedSection.excludedProductIds.includes(product.id)).map(product => <option key={product.id} value={product.id}>{product.name}</option>)}</select></label>{selectedSection.excludedProductIds.length > 0 && <div className="native-store-pins">{selectedSection.excludedProductIds.map(id => <div key={id}><span>{productById.get(id)?.name || id}</span><button onClick={() => editSection({ excludedProductIds: selectedSection.excludedProductIds.filter(item => item !== id) })}>Show again</button></div>)}</div>}</div></details></div></div>}
      <div className="surface-panel native-store-preview"><div className="native-store-heading"><h3><Monitor size={16} aria-hidden="true" />Live draft preview</h3><span>{checking ? 'Checking…' : previewSignature === signature ? 'Valid' : 'Needs correction'}</span></div><p>This previews game order using current server data. Placement presets are draft specifications and do not yet render on PS5.</p>{selectedSection && <><div className="native-store-preview-meta"><strong>{selectedSection.title}</strong><span>{selectedSection.type} · {selectedSection.layout.width} · {selectedSection.layout.height}</span></div>{previewSection?.featured && <div className="native-store-preview-art" style={{ backgroundImage: `linear-gradient(90deg, #0a1020 2%, transparent), url("${previewSection.featured.campaignUrl || previewSection.featured.heroUrl || previewSection.featured.coverUrl}")` }}><span>{selectedSection.headline || previewSection.featured.name}</span><small>{selectedSection.summary || previewSection.featured.description}</small></div>}<div className="native-store-preview-cards">{(previewSection?.items || []).map((product: NativeStoreProduct, index) => <div key={product.id}>{(product.tileUrl || product.heroUrl || product.coverUrl) && <img src={product.tileUrl || product.heroUrl || product.coverUrl} alt="" />}<span>{index + 1}. {product.name}</span></div>)}</div></>}</div>
    </div>
    </StorePreviewWorkspace>
  </div>;
}
