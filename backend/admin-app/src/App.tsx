import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { AlertCircle, ChevronDown, Image as ImageIcon, Package, Pencil, EyeOff, Users, Plus, Trash2, CheckCircle2, X, Database, Download, FileText, FolderOpen, Gamepad2, LayoutDashboard, LoaderCircle, LogOut,
  RefreshCw, Save, Search, Server as ServerIcon, ShieldCheck } from 'lucide-react';
import { api, ApiError, clearToken, getToken, setToken, shortConsoleId } from './api';
import type { CatalogAdmin, CatalogGame, CatalogPackage, ScanStatus,
  SetupStatus, StoreConsole, StoreGroup } from './api';
import NativeStoreEditor from './NativeStoreEditor';
import Downloads from './Downloads';
import Sources from './Sources';
import { DraftsContext, useUnsavedChanges } from './drafts';
import EditorDialog from './EditorDialog';

type Page = 'overview' | 'sources' | 'catalog' | 'native-store' | 'downloads' | 'consoles';
const pages: Array<{ id: Page; title: string; icon: typeof Database }> = [
  { id: 'overview', title: 'Overview', icon: LayoutDashboard },
  { id: 'sources', title: 'Sources', icon: FolderOpen },
  { id: 'catalog', title: 'Catalog', icon: Gamepad2 },
  { id: 'native-store', title: 'Native Store', icon: Database },
  { id: 'downloads', title: 'Downloads', icon: Download },
  { id: 'consoles', title: 'Consoles', icon: ShieldCheck },
];
function pageFromUrl(): Page {
  const section = window.location.pathname.replace(/\/$/, '').split('/').pop();
  return pages.find(item => item.id === section)?.id ?? 'overview';
}

const message = (cause: unknown) => cause instanceof Error ? cause.message : 'Request failed.';
const gameArt = (game: CatalogGame, products: Map<string, string>) =>
  game.packages.map(pkg => products.get(pkg.id)).find(Boolean) || '';
const size = (bytes?: number) => !bytes ? 'Size unknown' :
  bytes >= 1073741824 ? `${(bytes / 1073741824).toFixed(1)} GB` :
    `${(bytes / 1048576).toFixed(1)} MB`;

function UnsavedMark({ changed }: { changed: boolean }) {
  return changed ? <b className="unsaved-mark" role="img" aria-label="Unsaved change" title="Unsaved change">*</b> : null;
}

function samePermissions(left: string[], right: string[]) {
  return left.length === right.length && left.every(value => right.includes(value));
}

export default function App() {
  const [tokenText, setTokenText] = useState('');
  const [signedIn, setSignedIn] = useState(false);
  const [page, setPage] = useState<Page>(pageFromUrl);
  const [catalog, setCatalog] = useState<CatalogAdmin | null>(null);
  const [scan, setScan] = useState<ScanStatus | null>(null);
  const [consoles, setConsoles] = useState<StoreConsole[]>([]);
  const [groups, setGroups] = useState<{ revision: number; items: StoreGroup[] } | null>(null);
  const [error, setError] = useState('');
  const [pollError, setPollError] = useState('');
  const [notice, setNotice] = useState('');
  const [busy, setBusy] = useState(false);
  const polling = useRef(false);

  const historyIndex = useRef<number>(window.history.state?.adminIndex ?? 0);
  const [drafts] = useState(() => new Set<symbol>());
  const [pageVersion, setPageVersion] = useState(0);
  const confirmDiscard = useCallback(() =>
    !drafts.size || window.confirm('Discard unsaved changes on this page?'), [drafts]);

  useEffect(() => {
    function beforeUnload(event: BeforeUnloadEvent) {
      if (!drafts.size) return;
      event.preventDefault();
      event.returnValue = true;
    }
    window.addEventListener('beforeunload', beforeUnload);
    return () => window.removeEventListener('beforeunload', beforeUnload);
  }, [drafts]);

  useEffect(() => {
    if (!notice) return;
    const timeout = window.setTimeout(() => setNotice(''), 5000);
    return () => window.clearTimeout(timeout);
  }, [notice]);

  function followLocation() {
    setPage(pageFromUrl());
    setNotice('');
    setError('');
  }
  useEffect(() => {
    window.history.replaceState({ ...window.history.state, adminIndex: historyIndex.current }, '');
    function onPopState(event: PopStateEvent) {
      const nextIndex: number = event.state?.adminIndex ?? 0;
      const undo = historyIndex.current - nextIndex;
      // A canceled traversal keeps the editor mounted. The return traversal
      // lands on our current index, so it does not prompt a second time.
      if (!undo) return;
      if (!confirmDiscard()) {
        window.history.go(undo);
        return;
      }
      historyIndex.current = nextIndex;
      followLocation();
    }
    window.addEventListener('popstate', onPopState);
    return () => window.removeEventListener('popstate', onPopState);
  }, [confirmDiscard]);

  function followSection(event: React.MouseEvent<HTMLAnchorElement>) {
    if (event.button !== 0 || event.metaKey || event.ctrlKey || event.altKey || event.shiftKey) return;
    event.preventDefault();
    const path = event.currentTarget.pathname;
    if (window.location.pathname === path || !confirmDiscard()) return;
    const nextIndex = historyIndex.current + 1;
    window.history.pushState({ adminIndex: nextIndex }, '', path);
    historyIndex.current = nextIndex;
    followLocation();
  }

  async function load(signal?: AbortSignal, currentScan?: ScanStatus) {
    const token = getToken();
    if (!token) return;
    const [nextCatalog, nextScan, nextConsoles, nextGroups] = await Promise.all([
      api.catalogAdmin(), currentScan ?? api.scanStatus().catch(() => null), api.consoles(), api.groups(),
    ]);
    if (signal?.aborted || token !== getToken()) return;
    setCatalog(nextCatalog); setScan(nextScan); setConsoles(nextConsoles.items);
    setGroups(nextGroups); setSignedIn(true); setPollError('');
  }
  useEffect(() => {
    if (!getToken()) return;
    const controller = new AbortController();
    void load(controller.signal).catch(cause => {
      if (controller.signal.aborted) return;
      clearToken(); setSignedIn(false); setError(message(cause));
    });
    return () => controller.abort();
  }, []);
  const scanEnabled = !!scan;
  const catalogRevision = catalog?.revision;
  useEffect(() => {
    // The layout editor already checks its own published snapshot and scan.
    if (!signedIn || busy || page === 'native-store') return;
    const watchConsoles = page === 'consoles' || page === 'downloads' || page === 'overview';
    if (!scanEnabled && !watchConsoles) return;
    const controller = new AbortController();
    const { signal } = controller;
    let lastConsoleCheck = 0;
    async function poll() {
      if (polling.current || document.visibilityState !== 'visible') return;
      polling.current = true;
      try {
        if (scanEnabled) {
          const latest = await api.scanStatus();
          if (signal.aborted) return;
          if (latest.catalogRevision !== catalogRevision) {
            await load(signal, latest);
            return;
          }
          setScan(previous => JSON.stringify(previous) === JSON.stringify(latest) ? previous : latest);
        }
        if (watchConsoles && (page === 'consoles' || Date.now() - lastConsoleCheck >= 12000)) {
          const [devices, access] = await Promise.all([
            api.consoles(), page === 'consoles' ? api.groups() : null,
          ]);
          if (signal.aborted) return;
          setConsoles(devices.items);
          if (access) setGroups(access);
          lastConsoleCheck = Date.now();
        }
        setPollError('');
      } catch (cause) {
        if (!signal.aborted) setPollError(message(cause));
      } finally { polling.current = false; }
    }
    const timer = window.setInterval(() => void poll(), 3000);
    return () => { controller.abort(); window.clearInterval(timer); };
  }, [signedIn, busy, page, scanEnabled, catalogRevision]);
  async function connect(event: React.FormEvent) {
    event.preventDefault(); setBusy(true); setError('');
    try {
      const result = await api.adminLogin(tokenText);
      setToken(result.token);
      await load(); setTokenText('');
    }
    catch (cause) { clearToken(); setError(message(cause)); }
    finally { setBusy(false); }
  }
  async function refresh() {
    setBusy(true); setError('');
    try { await load(); } catch (cause) { setError(message(cause)); }
    finally { setBusy(false); }
  }
  function refreshPage() {
    if (page !== 'sources' && !confirmDiscard()) return;
    if (page === 'overview' || page === 'sources' || page === 'downloads' || drafts.size)
      setPageVersion(value => value + 1);
    void refresh();
  }
  function logout() {
    if (!confirmDiscard()) return;
    clearToken(); setSignedIn(false); setCatalog(null); setScan(null);
    setConsoles([]); setGroups(null); setNotice(''); setError('');
  }
  if (!signedIn) return <div className="login-screen"><div className="login-layout">
    <div className="login-copy"><span className="eyebrow">NATIVE PLAYSTATION STORE</span>
      <h1>Your Store.<br /><em>Your catalog.</em></h1>
      <p>Manage packages found in your media folders, arrange the native Store, and control which consoles can download.</p>
    </div>
    <form className="login-panel" onSubmit={event => void connect(event)}>
      <h2>Administrator access</h2>
      <p>Enter the password you chose during setup. Legacy admin tokens still work. Your session stays in this browser tab.</p>
      <label className="field"><span>Admin password</span><input type="password" value={tokenText}
        onChange={event => setTokenText(event.target.value)} autoComplete="current-password" required autoFocus /></label>
      <p className="hint">Use HTTPS for remote administration, or connect on a trusted private network.</p>
      {error && <div className="alert" role="alert">{error}</div>}
      <button className="btn btn-primary" disabled={busy} type="submit">
        {busy && <LoaderCircle className="spin" size={17} />} Open administration</button>
    </form>
  </div></div>;

  const title = pages.find(item => item.id === page)?.title || 'Overview';
  return <div className="app-shell">
    <aside className="sidebar">
      <div className="sidebar-brand"><div className="brand-mark">N</div><div className="brand-copy">
        <strong>NATIVE STORE</strong><span>ADMINISTRATION</span></div></div>
      <div className="sidebar-divider" /><span className="sidebar-caption">MANAGE STORE</span>
      <nav className="sidebar-nav" aria-label="Administration">
        {pages.map(item => <a className={`nav-item${page === item.id ? ' active' : ''}`}
          key={item.id} onClick={followSection} href={`/admin/${item.id}`} aria-current={page === item.id ? 'page' : undefined}>
          <item.icon size={18} aria-hidden="true" />{item.title}</a>)}
      </nav>
      <div className="sidebar-bottom"><span>Self hosted · Native Store only</span><br />
        <button className="logout" onClick={logout}><LogOut size={14} /> Sign out</button></div>
    </aside>
    <div className="main-area">
      <main className="content">
        <div className="page-title-block"><div>
          <h1>{title}</h1><p>{page === 'native-store' ? 'Arrange tabs, shelves, artwork and the games they show.' :
            page === 'sources' ? 'Manage PS5 and PS4 package folders without restarting the server.' :
            page === 'catalog' ? scan ? 'PS5 and PS4 PKGs found automatically across your configured folders.' :
              'Review the packages in your catalog file.' :
              page === 'downloads' ? 'Watch active and queued package transfers.' :
              page === 'consoles' ? 'Approve consoles and choose their download access.' :
                'Your catalog and Store at a glance.'}</p></div>
          {page !== 'native-store' && <button className="btn btn-soft btn-small" disabled={busy}
            onClick={refreshPage}><RefreshCw size={15} /> Refresh</button>}
        </div>
        {(error || pollError) && <div className="alert" role="alert">{error || pollError}</div>}
        <div className="notification-region" role="status">
          {notice && <button className="success-notification" type="button"
            aria-label={`${notice} Dismiss notification`} onClick={() => setNotice('')}>
            <CheckCircle2 size={17} aria-hidden="true" />
            <span>{notice}</span>
            <X size={15} aria-hidden="true" />
          </button>}
        </div>
        <DraftsContext.Provider value={drafts}>
        {page === 'overview' && <Overview catalog={catalog} scan={scan} refreshVersion={pageVersion} consoles={consoles}
          onScan={async () => { setBusy(true); setError(''); try {
            const result = await api.scan(); await load();
            setPageVersion(value => value + 1);
            setNotice(`Scan complete. ${result.indexed} indexed, ${result.errors} errors.`);
          } catch (cause) { setError(message(cause)); } finally { setBusy(false); } }}
          busy={busy} followSection={followSection} />}
        {page === 'sources' && <Sources refreshVersion={pageVersion} catalogRevision={catalogRevision}
          onSaved={refresh} reportNotice={setNotice} />}
        {page === 'catalog' && catalog && <Catalog key={pageVersion} catalog={catalog}
          refresh={refresh} reportNotice={setNotice} />}
        {page === 'native-store' && <NativeStoreEditor />}
        {page === 'downloads' && <Downloads key={pageVersion} consoles={consoles} />}
        {page === 'consoles' && <ConsoleAccess key={pageVersion} consoles={consoles} groups={groups}
          refresh={refresh} reportError={setError} reportNotice={setNotice} />}
        </DraftsContext.Provider>
      </main>
    </div>
  </div>;
}

function Overview({ catalog, scan, refreshVersion, consoles, onScan, busy, followSection }: {
  catalog: CatalogAdmin | null; scan: ScanStatus | null; refreshVersion: number;
  consoles: StoreConsole[];
  onScan: () => Promise<void>; busy: boolean;
  followSection: React.MouseEventHandler<HTMLAnchorElement>;
}) {
  // Folder checks can wait on a disconnected share. Never put them on the
  // critical path for signing in, saving edits or opening other admin pages.
  const [setup, setSetup] = useState<SetupStatus | null>();
  useEffect(() => {
    const controller = new AbortController();
    void api.setupStatus(controller.signal).then(result => {
      if (!controller.signal.aborted) setSetup(result);
    }).catch(() => { if (!controller.signal.aborted) setSetup(null); });
    return () => controller.abort();
  }, [catalog?.revision, refreshVersion]);
  const games = catalog?.catalog.games || [];
  const packages = games.reduce((count, game) => count + game.packages.length, 0);
  const ps5Packages = games.reduce((count, game) =>
    count + game.packages.filter(item => (item.platform || game.platform) === 'PS5').length, 0);
  const ps4Packages = games.reduce((count, game) =>
    count + game.packages.filter(item => (item.platform || game.platform) === 'PS4').length, 0);
  const basePackages = games.reduce((count, game) =>
    count + game.packages.filter(item => item.type === 'base').length, 0);
  const missingBaseGames = scan?.status === 'ready' && packages > 0 && basePackages === 0;
  const foldersReady = setup?.directories.length && setup.directories.every(item => item.readable);
  const serverReady = !!foldersReady && !!setup?.origin.reachable;
  const scanProblem = !!scan && (scan.status === 'error' ||
    !!scan.errors || !!scan.unavailableRoots || !!scan.unreadableDirectories);
  const statusTitle = setup === undefined ? 'Checking server and folders…' :
    !setup ? 'Setup status unavailable' : !serverReady ? 'Check your connection' :
    scanProblem ? 'Check your package scan' : missingBaseGames ? 'No base games found' :
    setup.packages > 0 ? 'Ready for your PS5' : scan?.pending ? 'Waiting for files to finish copying' :
    'Ready to add packages';
  const StatusIcon = serverReady && !scanProblem && !missingBaseGames ? CheckCircle2 : AlertCircle;
  return <div className="overview">
    <dl className="overview-metrics surface-panel" aria-label="Store totals">
      {[
        { label: 'Games', icon: Gamepad2, value: games.length, detail: setup ?
          `${setup.directories.length} source folder${setup.directories.length === 1 ? '' : 's'}` : 'In the catalog' },
        { label: 'Packages', icon: Package, value: packages, detail: `${ps5Packages} PS5 · ${ps4Packages} PS4` },
        { label: 'Consoles', icon: ShieldCheck, value: consoles.length, detail: `${consoles.filter(item => item.approved && !item.revoked).length} approved` },
        { label: 'Catalog revision', icon: Database, value: catalog?.revision ?? '—', detail: 'Published version' },
      ].map(({ label, icon: Icon, value, detail }) => <div key={label}>
        <dt><Icon size={16} aria-hidden="true" />{label}</dt>
        <dd><strong>{value}</strong><small>{detail}</small></dd>
      </div>)}
    </dl>
    <div className="overview-panels">
      <section className="surface-panel overview-panel">
        <h2><ServerIcon size={17} aria-hidden="true" />Server and folders</h2>
        <div className="overview-readiness" data-ready={StatusIcon === CheckCircle2}>
          <StatusIcon size={16} aria-hidden="true" /><strong>{statusTitle}</strong>
        </div>
        {missingBaseGames && <p>Add a folder with base game packages. The current catalog contains only updates or add-ons.</p>}
        {setup && <ul className="overview-checks">
          <li><div><strong>PS5 server address</strong><code>{setup.publicOrigin}</code></div>
            <small>{setup.origin.reachable ? 'Reachable' : setup.origin.message}</small></li>
          {setup.directories.map(item => <li key={item.id}>
            <div><strong>{item.id}</strong><code>{item.path}</code></div>
            <small>{item.readable ? `Readable · ${item.indexedPackages ?? 0} indexed (${item.ps5Packages ?? 0} PS5, ${item.ps4Packages ?? 0} PS4)` : item.message}</small>
          </li>)}
        </ul>}
      </section>
      <section className="surface-panel overview-panel">
        <div className="overview-panel-head"><h2><Search size={17} aria-hidden="true" />Package discovery</h2>
          {scan && <button className="btn btn-soft btn-small" onClick={() => void onScan()} disabled={busy}>
            <RefreshCw size={14} />Rescan folders</button>}
        </div>
        <p>{scan ? 'Package folders and their subfolders are scanned automatically.' :
          'Automatic scanning is off. Edit the catalog file to add packages.'}</p>
        <dl className="overview-scan">{[
          ['Scan status', scan?.status ?? 'Unavailable'], ['Indexed packages', scan?.indexed ?? '—'],
          ['Base games', basePackages], ['Pending files', scan?.pending ?? '—'], ['Errors', scan?.errors ?? '—'],
        ].map(([label, value]) => <div key={label}><dt>{label}</dt><dd>{value}</dd></div>)}</dl>
        {scan?.error && <p className="download-attention">{scan.error}</p>}
        {!!scan?.pending && <p>Pending files appear after copying finishes and their sizes settle.</p>}
      </section>
    </div>
    <nav className="surface-panel overview-panel" aria-label="Store shortcuts">
      <h2><LayoutDashboard size={17} aria-hidden="true" />Manage your Store</h2>
      <div className="overview-links">{[
        { title: 'Manage folders', page: 'sources', icon: FolderOpen },
        { title: 'Edit catalog', page: 'catalog', icon: Gamepad2 },
        { title: 'Edit layout', page: 'native-store', icon: LayoutDashboard },
        { title: 'Manage consoles', page: 'consoles', icon: ShieldCheck },
      ].map(({ title, page, icon: Icon }) => <a key={page} className="btn btn-soft btn-small"
        href={`/admin/${page}`} onClick={followSection}><Icon size={15} aria-hidden="true" />{title}</a>)}</div>
    </nav>
  </div>;
}

const GAMES_PER_PAGE = 10;

function catalogSaveError(cause: unknown) {
  if (cause instanceof ApiError && cause.status === 409 && cause.message.includes('active package transfers'))
    return 'Wait for active package transfers to finish before saving. Your edits are still here. Check Downloads in another tab, then try again.';
  return message(cause);
}

function Catalog({ catalog, refresh, reportNotice }: {
  catalog: CatalogAdmin; refresh: () => Promise<void>;
  reportNotice: (text: string) => void;
}) {
  const [query, setQuery] = useState('');
  const [gamePage, setGamePage] = useState(1);
  const [platformFilter, setPlatformFilter] = useState<'ALL' | 'PS5' | 'PS4'>('ALL');
  const [sourceFilter, setSourceFilter] = useState<string>('ALL');
  const [selected, setSelected] = useState<CatalogGame | null>(null);
  const [editorSection, setEditorSection] = useState<'details' | 'packages'>('details');
  const [editorError, setEditorError] = useState('');
  const [artworkExpanded, setArtworkExpanded] = useState(false);
  const [editorNotice, setEditorNotice] = useState('');
  const [packageEdit, setPackageEdit] = useState<CatalogPackage | null>(null);
  const [busy, setBusy] = useState(false);
  const [title, setTitle] = useState('');
  const [description, setDescription] = useState('');
  const [genres, setGenres] = useState('');
  const [hidden, setHidden] = useState(false);
  const [coverDirectory, setCoverDirectory] = useState('');
  const [coverFile, setCoverFile] = useState('');
  const [heroDirectory, setHeroDirectory] = useState('');
  const [heroFile, setHeroFile] = useState('');
  const [pkgType, setPkgType] = useState<'base' | 'update' | 'dlc'>('base');
  const [pkgTitle, setPkgTitle] = useState('');
  const [pkgGameId, setPkgGameId] = useState('');
  const [artMap, setArtMap] = useState(() => new Map<string, string>());
  const currentGame = selected && catalog.catalog.games.find(game => game.id === selected.id);
  const packages = currentGame?.packages ?? [];
  const detailsDirty = !!selected && (title !== selected.title ||
    description !== (selected.description || '') || genres !== (selected.genres || []).join(', ') ||
    hidden !== !!selected.hidden || coverDirectory !== (selected.cover?.directory || '') ||
    coverFile !== (selected.cover?.file || '') || heroDirectory !== (selected.hero?.directory || '') ||
    heroFile !== (selected.hero?.file || ''));
  const packageDirty = !!packageEdit && (pkgType !== packageEdit.type ||
    pkgTitle !== packageEdit.title || pkgGameId !== selected?.id);
  useUnsavedChanges(detailsDirty || packageDirty);

  function closeEditor() {
    setSelected(null);
    setPackageEdit(null);
  }
  function dismiss() {
    if (busy || ((detailsDirty || packageDirty) &&
        !window.confirm('Discard unsaved game and package edits?'))) return;
    closeEditor();
  }
  function cancelPackage() {
    if (packageDirty && !window.confirm('Discard unsaved package edits?')) return;
    setPackageEdit(null);
    setEditorError('');
  }

  useEffect(() => { let live = true; void api.nativeStoreLayout().then(result => {
    if (live) setArtMap(new Map(result.products.filter(product => product.packageId)
      .map(product => [product.packageId!, product.coverUrl || product.tileUrl])));
  }).catch(() => {}); return () => { live = false; }; }, [catalog.revision]);
  const sourceIds = useMemo(() => {
    const ids = new Set<string>();
    for (const game of catalog.catalog.games)
      for (const pkg of game.packages)
        if (pkg.file?.directory) ids.add(pkg.file.directory);
    return [...ids].sort();
  }, [catalog.catalog.games]);
  const source = sourceIds.includes(sourceFilter) ? sourceFilter : 'ALL';
  const games = useMemo(() => {
    const search = query.trim().toLowerCase();
    return catalog.catalog.games.filter(game => {
      if ((platformFilter !== 'ALL' || source !== 'ALL') && !game.packages.some(pkg =>
        (source === 'ALL' || pkg.file?.directory === source) &&
        (platformFilter === 'ALL' || (pkg.platform || game.platform || 'PS5') === platformFilter))) return false;
      if (!search) return true;
      const fields = [game.title, game.id, ...game.packages.flatMap(pkg =>
        [pkg.title, pkg.id, pkg.titleId, pkg.contentId, pkg.file?.path])];
      return fields.some(field => field?.toLowerCase().includes(search));
    });
  }, [catalog.catalog.games, platformFilter, source, query]);
  const pageCount = Math.max(1, Math.ceil(games.length / GAMES_PER_PAGE));
  const currentPage = Math.min(gamePage, pageCount);
  const start = (currentPage - 1) * GAMES_PER_PAGE;
  const visibleGames = games.slice(start, start + GAMES_PER_PAGE);
  function open(game: CatalogGame) {
    setEditorSection('details'); setArtworkExpanded(false); setEditorError(''); setEditorNotice('');
    setPackageEdit(null); loadDetails(game);
  }
  function loadDetails(game: CatalogGame) {
    setSelected(game); setTitle(game.title);
    setDescription(game.description || ''); setGenres((game.genres || []).join(', '));
    setHidden(!!game.hidden); setCoverDirectory(game.cover?.directory || '');
    setCoverFile(game.cover?.file || ''); setHeroDirectory(game.hero?.directory || '');
    setHeroFile(game.hero?.file || '');
  }
  async function saveGame(event: React.FormEvent) {
    event.preventDefault();
    if (!selected || busy) return;
    setBusy(true); setEditorError(''); setEditorNotice('');
    try {
      const updated = structuredClone(catalog.catalog);
      const game = updated.games.find(item => item.id === selected.id);
      if (!game) throw new Error('Game is no longer in the catalog.');
      // The package save or a scan can change detected fields while this form is open.
      // Apply only the fields the admin actually edited to the latest manifest.
      if (title !== selected.title) {
        if (!title.trim()) throw new Error('Enter a game title.');
        game.title = title.trim();
      }
      if (description !== (selected.description || '')) game.description = description.trim();
      if (genres !== (selected.genres || []).join(', '))
        game.genres = genres.split(',').map(item => item.trim()).filter(Boolean);
      if (hidden !== !!selected.hidden) game.hidden = hidden;
      const detected = catalog.detected?.games.find(item => item.id === selected.id);
      function artwork(directory: string, file: string, kind: 'cover' | 'hero') {
        if (!directory) return detected?.[kind] ?? null;
        if (!file.trim()) throw new Error(`Enter a ${kind} file or select detected artwork.`);
        return { directory, file: file.trim() };
      }
      if (coverDirectory !== (selected.cover?.directory || '') || coverFile !== (selected.cover?.file || ''))
        game.cover = artwork(coverDirectory, coverFile, 'cover');
      if (heroDirectory !== (selected.hero?.directory || '') || heroFile !== (selected.hero?.file || ''))
        game.hero = artwork(heroDirectory, heroFile, 'hero');
      await api.updateCatalog(catalog.revision, updated);
      await refresh();
      if (packageDirty) {
        loadDetails(game);
        setEditorSection('packages');
        setEditorNotice('Game saved. Your package edits are still open.');
      } else {
        closeEditor();
        reportNotice(`${game.title} saved.`);
      }
    } catch (cause) { setEditorError(catalogSaveError(cause)); } finally { setBusy(false); }
  }
  function openPackage(pkg: CatalogPackage, game: CatalogGame) {
    if (packageEdit?.id !== pkg.id) {
      if (packageDirty && !window.confirm('Discard unsaved package edits?')) return;
      setEditorError(''); setEditorNotice('');
      setPackageEdit(pkg); setPkgType(pkg.type); setPkgTitle(pkg.title); setPkgGameId(game.id);
    }
    requestAnimationFrame(() => document.getElementById('package-editor')?.scrollIntoView({ block: 'nearest' }));
  }
  async function savePackage(event: React.FormEvent) {
    event.preventDefault();
    if (!packageEdit || !selected || busy) return;
    setBusy(true); setEditorError(''); setEditorNotice('');
    try {
      if (detailsDirty && packages.length <= 1 && pkgGameId.trim() !== selected.id)
        throw new Error('Save your game details before moving the last package to another game.');
      const patch: Record<string, string> = {};
      if (pkgType !== packageEdit.type) patch.type = pkgType;
      if (pkgTitle !== packageEdit.title) patch.title = pkgTitle.trim();
      if (pkgGameId !== selected.id) patch.gameId = pkgGameId.trim();
      await api.updatePackage(packageEdit.id, patch);
      await refresh();
      if (detailsDirty) {
        setPackageEdit(null); setEditorSection('details');
        setEditorNotice('Package saved. Your game details are still open.');
      } else {
        closeEditor();
        reportNotice('Package correction saved.');
      }
    } catch (cause) { setEditorError(catalogSaveError(cause)); } finally { setBusy(false); }
  }
  const coverUrl = selected ? gameArt(selected, artMap) : '';
  return <div className="stack">
    <section className="surface-panel" aria-labelledby="catalog-library-title">
      <div className="toolbar catalog-toolbar">
        <h2 id="catalog-library-title"><Gamepad2 size={18} aria-hidden="true" />Game library</h2>
        <div className="catalog-filters">
          <label className="search-box"><Search size={16} aria-hidden="true" />
            <input type="search" aria-label="Search games or packages" placeholder="Search catalog"
              value={query} onChange={event => { setQuery(event.target.value); setGamePage(1); }} /></label>
        <div className="filter-pills" role="group" aria-label="Platform filter">
          {(['ALL', 'PS5', 'PS4'] as const).map(item => (
            <button key={item} type="button"
              className={`filter-pill${platformFilter === item ? ' active' : ''}`}
              aria-pressed={platformFilter === item} onClick={() => { setPlatformFilter(item); setGamePage(1); }}>{item === 'ALL' ? 'All platforms' : item}</button>
          ))}
        </div>
        {sourceIds.length > 1 && (
          <div className="folder-filter"><select aria-label="Source folder filter" className="filter-select"
            value={source} onChange={event => { setSourceFilter(event.target.value); setGamePage(1); }}>
            <option value="ALL">All folders</option>
            {sourceIds.map(id => <option key={id} value={id}>{id}</option>)}
          </select><ChevronDown size={14} aria-hidden="true" /></div>
        )}
        </div>
      </div>
      <div className="table-scroll"><table><thead><tr><th>GAME</th><th>PLATFORM</th><th>SOURCE</th><th>PACKAGES</th><th>STATUS</th><th></th></tr></thead>
        <tbody>{visibleGames.map(game => {
          const platforms = [...new Set(game.packages.map(pkg => pkg.platform || game.platform || 'PS5'))];
          const dirs = [...new Set(game.packages.map(pkg => pkg.file?.directory).filter(Boolean))];
          return <tr key={game.id} className="editable-game" onClick={event => {
            event.currentTarget.querySelector('button')?.focus({ preventScroll: true });
            open(game);
          }}><td><div className="table-game">
            {gameArt(game, artMap) && <img src={gameArt(game, artMap)} alt="" />}
            <div><strong>{game.title}</strong><small>{game.id}</small></div></div></td>
            <td><div className="badge-row">{platforms.map(p => (
              <span key={p} className={`platform-pill platform-${p.toLowerCase()}`}>{p}</span>
            ))}</div></td>
            <td><span className="muted">{dirs.join(', ') || '—'}</span></td>
            <td>{game.packages.length}</td><td><span className={`status-pill${game.hidden ? '' : ' status-ok'}`}>
              {game.hidden ? 'Hidden' : 'Visible'}</span></td><td>
              <button className="table-action" type="button" aria-label={`Edit ${game.title}`} aria-haspopup="dialog">Edit game</button></td></tr>;
        })}</tbody>
      </table>{!games.length && <div className="empty">No matching games.</div>}</div>
      {games.length > 0 && <div className="catalog-page-footer">
        <span className="muted" role="status">{start + 1}–{start + visibleGames.length} of {games.length} {games.length === 1 ? 'game' : 'games'}</span>
        {pageCount > 1 && <nav aria-label="Game library pages">
          <button type="button" className="btn btn-soft btn-small" disabled={currentPage === 1}
            onClick={() => setGamePage(currentPage - 1)}>Previous</button>
          <span>Page {currentPage} of {pageCount}</span>
          <button type="button" className="btn btn-soft btn-small" disabled={currentPage === pageCount}
            onClick={() => setGamePage(currentPage + 1)}>Next</button>
        </nav>}
      </div>}
    </section>
    {selected && <EditorDialog label={`Edit ${selected.title}`} onDismiss={dismiss}>
    <div className="surface-panel editor-dialog game-editor" id="catalog-editor" aria-busy={busy}>
      <header className="game-editor-header">
        <div className="game-editor-cover">{coverUrl ? <img src={coverUrl} alt="" /> : <Gamepad2 size={26} />}</div>
        <div className="game-editor-identity"><h2>{selected.title}</h2>
          <small>{[selected.platform, selected.id].filter(Boolean).join(' · ')}</small></div>
        <button type="button" className="game-editor-close" aria-label="Close game editor"
          disabled={busy} onClick={dismiss}><X size={18} /></button>
      </header>
      <div className="game-editor-nav" role="group" aria-label="Game editor sections">
        <button type="button" aria-pressed={editorSection === 'details'} onClick={() => setEditorSection('details')}>
          <Pencil size={14} />Game details<UnsavedMark changed={detailsDirty} /></button>
        <button type="button" aria-pressed={editorSection === 'packages'} onClick={() => setEditorSection('packages')}>
          <Package size={15} />Packages <span>{packages.length}</span><UnsavedMark changed={packageDirty} /></button>
      </div>
      {editorError && <p className="alert" role="alert">{editorError}</p>}
      {editorNotice && <p className="editor-notice" role="status">{editorNotice}</p>}
      <div className="game-editor-scroll" inert={busy}>
      <form hidden={editorSection !== 'details'} id="game-metadata" onSubmit={event => void saveGame(event)}>
        <div className="form-grid"><label className="field"><span>Game title</span><input value={title} required
          onChange={event => setTitle(event.target.value)} /></label>
          <label className="field"><span>Genres <small>(comma-separated)</small></span><input value={genres}
            onChange={event => setGenres(event.target.value)} /></label></div>
        <label className="field"><span>Description</span><textarea value={description}
          onChange={event => setDescription(event.target.value)} /></label>
        <label className="game-visibility"><EyeOff size={16} /><span>Hide from Store</span>
          <input type="checkbox" role="switch" checked={hidden} onChange={event => setHidden(event.target.checked)} /></label>
        <div className="game-art-settings">
          <button type="button" aria-expanded={artworkExpanded} aria-controls="game-art-fields"
            onClick={() => setArtworkExpanded(open => !open)}>
            <ImageIcon size={16} aria-hidden="true" />Artwork settings
            <span aria-hidden="true">{artworkExpanded ? '▾' : '▸'}</span>
          </button>
          <div className="console-disclosure" id="game-art-fields" inert={!artworkExpanded}>
            <div className="console-disclosure-clip">
        <div className="form-grid"><label className="field"><span>Cover artwork folder</span>
          <select value={coverDirectory} onChange={event => setCoverDirectory(event.target.value)}>
            <option value="">Detected artwork</option>{catalog.artworkRoots.map(root => <option key={root}>{root}</option>)}</select></label>
          <label className="field"><span>Cover file</span><input value={coverFile} placeholder="Optional image file"
            onChange={event => setCoverFile(event.target.value)} /></label>
          <label className="field"><span>Hero artwork folder</span>
            <select value={heroDirectory} onChange={event => setHeroDirectory(event.target.value)}>
              <option value="">Detected artwork</option>{catalog.artworkRoots.map(root => <option key={root}>{root}</option>)}</select></label>
          <label className="field"><span>Hero file</span><input value={heroFile} placeholder="Optional image file"
            onChange={event => setHeroFile(event.target.value)} /></label></div>
            </div>
          </div>
        </div>
      </form>
      {editorSection === 'packages' && <div>
        {!packages.length && <p className="muted">No packages for this game.</p>}
        <div className="game-package-list">{packages.map(pkg => <div className="game-package-row" key={pkg.id}>
          <Package size={16} aria-hidden="true" />
          <div><strong>{pkg.title}</strong><small>{[pkg.type === 'base' ? 'Base game' : pkg.type === 'update' ? 'Update' : 'Add-on',
            pkg.platform || selected.platform, pkg.minimumFirmware && `Minimum firmware ${pkg.minimumFirmware}`,
            size(pkg.sizeBytes), pkg.file?.directory].filter(Boolean).join(' · ')}</small></div>
          {catalog.detected && <button className="btn btn-soft btn-small" onClick={() => openPackage(pkg, selected)}
            aria-label={`Edit package ${pkg.title}`}><Pencil size={13} />Edit</button>}
        </div>)}</div>
      {packageEdit && <form className="surface-panel panel-pad stack" id="package-editor" style={{ marginTop: 16 }}
        onSubmit={event => void savePackage(event)}><h3>Correct package</h3>
        <div className="form-grid"><label className="field"><span>Package type</span><select value={pkgType}
          onChange={event => setPkgType(event.target.value as typeof pkgType)}>
          <option value="base">Base game</option><option value="update">Update</option>
          <option value="dlc">Add-on</option></select></label>
          <label className="field"><span>Package title</span><input value={pkgTitle}
            onChange={event => setPkgTitle(event.target.value)} /></label>
          <label className="field"><span>Group under game ID</span><input value={pkgGameId}
            onChange={event => setPkgGameId(event.target.value)} /></label></div>
        <div className="panel-actions"><button className="btn btn-primary btn-small" disabled={busy || !packageDirty} type="submit">Save package</button>
          <button className="btn btn-soft btn-small" type="button" onClick={cancelPackage}>Cancel</button></div>
      </form>}</div>}
      </div>
      {editorSection === 'details' && <footer className="game-editor-footer">
        <button className="btn btn-soft btn-small" type="button" disabled={busy} onClick={dismiss}>Cancel</button>
        <button className="btn btn-primary btn-small" disabled={busy || !detailsDirty} form="game-metadata" type="submit">
          <Save size={15} />{busy ? 'Saving…' : 'Save game'}</button>
      </footer>}
    </div></EditorDialog>}
  </div>;
}

function ConsoleAccess({ consoles, groups, refresh, reportError, reportNotice }: {
  consoles: StoreConsole[]; groups: { revision: number; items: StoreGroup[] } | null;
  refresh: () => Promise<void>; reportError: (text: string) => void;
  reportNotice: (text: string) => void;
}) {
  const [groupSnapshot, setGroupSnapshot] = useState(groups);
  const [draftGroups, setDraftGroups] = useState<StoreGroup[]>(groups?.items || []);
  const [busy, setBusy] = useState(false);
  const [zipExpanded, setZipExpanded] = useState(false);
  const [reportIp, setReportIp] = useState('');
  const [collecting, setCollecting] = useState(false);
  const savedGroups = groupSnapshot?.items ?? [];
  const groupsDirty = draftGroups.length !== savedGroups.length || draftGroups.some((group, index) => {
    const saved = savedGroups[index];
    return !saved || group.id !== saved.id || group.name !== saved.name ||
      !samePermissions(group.permissions, saved.permissions);
  });
  useUnsavedChanges(groupsDirty);
  useEffect(() => {
    if (groups && !groupsDirty && (!groupSnapshot || groups.revision > groupSnapshot.revision)) {
      setGroupSnapshot(groups);
      setDraftGroups(groups.items);
    }
  }, [groups, groupSnapshot, groupsDirty]);
  async function collectReport(event: React.FormEvent) {
    event.preventDefault(); setCollecting(true); reportError('');
    try {
      const { archive, availability } = await api.downloadCompatibilityReport(reportIp.trim());
      const url = URL.createObjectURL(archive);
      const link = document.createElement('a');
      link.href = url;
      link.download = 'NativeStore-compatibility-report.zip';
      document.body.appendChild(link);
      link.click();
      link.remove();
      window.setTimeout(() => URL.revokeObjectURL(url), 30000);
      const notices: Record<string, string> = {
        complete: 'Compatibility report downloaded with both PS5 status files.',
        partial: 'Report downloaded, but one PS5 status file was missing. Check report.json before sharing.',
        'no-files': 'Report downloaded, but no PS5 status files exist yet. Open Store for 30 seconds, then collect again.',
        'ftp-unavailable': 'Report downloaded, but PS5 FTP status files could not be read. Check FTP on port 2121, then collect again.',
      };
      reportNotice(notices[availability] || 'Compatibility report downloaded. Check report.json before sharing.');
    } catch (cause) { reportError(message(cause)); }
    finally { setCollecting(false); }
  }
  async function saveConsole(consoleId: string, patch: Record<string, unknown>) {
    setBusy(true); reportError('');
    try { await api.updateConsole(consoleId, patch); await refresh(); reportNotice('Console access saved.'); }
    catch (cause) { reportError(message(cause)); } finally { setBusy(false); }
  }
  async function saveGroups() {
    if (!groupSnapshot || busy) return;
    setBusy(true); reportError('');
    try {
      const saved = await api.updateGroups(groupSnapshot.revision, draftGroups);
      setGroupSnapshot(saved); setDraftGroups(saved.items);
      await refresh(); reportNotice('Groups saved.');
    }
    catch (cause) { reportError(message(cause)); } finally { setBusy(false); }
  }
  function addGroup() {
    // Removing a group does not remove its ID from existing console assignments.
    const used = new Set([...draftGroups.map(item => item.id), ...savedGroups.map(item => item.id),
      ...consoles.flatMap(item => item.groups)]);
    let number = 1; while (used.has(`group-${number}`)) number++;
    setDraftGroups([...draftGroups, { id: `group-${number}`, name: `New group ${number}`, permissions: ['catalog.read'] }]);
  }
  return <div className="stack"><section className="surface-panel console-list-panel">
    <h2 className="console-list-title"><ShieldCheck size={18} />Registered consoles <span className="console-count">{consoles.length}</span></h2>
    <div className="list-grid console-grid">{consoles.map(item =>
      <ConsoleCard key={item.consoleId} item={item} groups={groups?.items ?? []} busy={busy}
        save={patch => void saveConsole(item.consoleId, patch)} />)}
      </div>
    {!consoles.length && <p className="console-list-empty">Connect a console to the Store to see it here.</p>}
    </section>
    <form className="surface-panel firmware-report" aria-labelledby="firmware-report-title"
      onSubmit={event => void collectReport(event)}>
      <h2 id="firmware-report-title"><FileText size={17} aria-hidden="true" /> Firmware compatibility report</h2>
      <p id="firmware-report-help">If the original Store is blank or says “Can’t load,” leave it open for
        30 seconds. Then start FTP on your PS5 on port <strong>2121</strong>.</p>
      <div className="firmware-report-controls">
        <label className="field"><span>PS5 LAN IP address</span><input value={reportIp} disabled={collecting}
          onChange={event => setReportIp(event.target.value)} inputMode="decimal"
          aria-describedby="firmware-report-help" placeholder="PS5 IP address" required /></label>
        <button className="btn btn-primary btn-small" disabled={collecting} type="submit">
          {collecting ? <LoaderCircle className="spin" size={15} aria-hidden="true" /> :
            <Download size={15} aria-hidden="true" />}
          {collecting ? 'Collecting…' : 'Download report'}
        </button>
      </div>
      <div className="firmware-report-details">
        <button type="button" aria-expanded={zipExpanded} aria-controls="firmware-zip-contents"
          onClick={() => setZipExpanded(open => !open)}>
          <span aria-hidden="true">{zipExpanded ? '▾' : '▸'}</span> What’s in the ZIP?
        </button>
        <div id="firmware-zip-contents" className="console-disclosure" inert={!zipExpanded}>
          <div className="console-disclosure-clip">
            <p>Only validated status fields are collected. Check <code>report.json</code> for missing files before sharing.</p>
          </div>
        </div>
      </div>
    </form>
    <section className="surface-panel access-groups" aria-labelledby="access-groups-title">
      <div className="access-groups-heading">
        <div><h2 id="access-groups-title"><Users size={17} aria-hidden="true" /><span><UnsavedMark changed={groupsDirty} />Access groups</span></h2>
          <p>Each console combines its direct permissions with all its groups. Browse access is required to connect.</p></div>
        <div className="panel-actions">
          <button className="btn btn-soft btn-small" disabled={busy || draftGroups.length >= 100} onClick={addGroup}><Plus size={14} />Add group</button>
          <button className="btn btn-primary btn-small" disabled={busy || !groupsDirty} onClick={() => void saveGroups()}><Save size={14} />Save groups</button>
        </div>
      </div>
      {!draftGroups.length && <p>Add a group to give multiple consoles the same permissions.</p>}
      <div className="group-list" inert={busy}>{draftGroups.map((group, index) => {
        const saved = savedGroups.find(row => row.id === group.id);
        return <div className="group-row" key={group.id}>
          <label className="field"><span><UnsavedMark changed={!saved || saved.name !== group.name} />Group name</span><input value={group.name} maxLength={80}
            onChange={event => setDraftGroups(current => current.map((row, i) => i === index ?
              { ...row, name: event.target.value } : row))} /></label>
          <div className="group-switches">{(['catalog.read', 'package.download'] as const).map(permission =>
            <label key={permission}><input type="checkbox" role="switch" checked={group.permissions.includes(permission)}
              onChange={event => setDraftGroups(current => current.map((row, i) => i === index ?
                { ...row, permissions: event.target.checked ? [...row.permissions, permission] :
                  row.permissions.filter(value => value !== permission) } : row))} />
              <span><UnsavedMark changed={!!saved && saved.permissions.includes(permission) !== group.permissions.includes(permission)} />
                {permission === 'catalog.read' ? 'Browse catalog' : 'Download packages'}</span></label>)}</div>
          <button className="group-remove" aria-label={`Remove ${group.name || group.id}`}
            onClick={() => setDraftGroups(current => current.filter(row => row.id !== group.id))}>
            <Trash2 size={14} aria-hidden="true" />Remove</button>
        </div>;
      })}</div>
    </section>
  </div>;
}

function ConsoleCard({ item, groups, busy, save }: {
  item: StoreConsole; groups: StoreGroup[]; busy: boolean;
  save: (patch: Record<string, unknown>) => void;
}) {
  const [expanded, setExpanded] = useState(false);
  const panelId = `console-settings-${item.consoleId}`;
  const [name, setName] = useState(item.name ?? '');
  const [approved, setApproved] = useState(item.approved);
  const [speed, setSpeed] = useState(item.speedLimitMbps);
  const [selectedGroups, setSelectedGroups] = useState(item.groups);
  const [permissions, setPermissions] = useState(item.permissions);
  const patch: Record<string, unknown> = {};
  if (name.trim() !== (item.name ?? '')) patch.name = name.trim();
  if (approved !== item.approved) patch.approved = approved;
  if (speed !== item.speedLimitMbps) patch.speedLimitMbps = speed;
  if (!samePermissions(selectedGroups, item.groups)) patch.groups = selectedGroups;
  if (!samePermissions(permissions, item.permissions)) patch.permissions = permissions;
  const dirty = Object.keys(patch).length > 0;
  useUnsavedChanges(dirty);
  const serverFields = JSON.stringify([item.name, item.approved, item.speedLimitMbps,
    item.groups, item.permissions]);
  const previousServer = useRef({ consoleId: item.consoleId, name: item.name ?? '',
    approved: item.approved, speed: item.speedLimitMbps,
    groups: [...item.groups], permissions: [...item.permissions] });
  useEffect(() => {
    const previous = previousServer.current;
    const differentConsole = item.consoleId !== previous.consoleId;
    const sameList = (left: string[], right: string[]) =>
      left.length === right.length && left.every((value, index) => value === right[index]);
    // Refresh each untouched field without erasing edits during scan polling.
    if (differentConsole || name === previous.name) setName(item.name ?? '');
    if (differentConsole || approved === previous.approved) setApproved(item.approved);
    if (differentConsole || speed === previous.speed) setSpeed(item.speedLimitMbps);
    if (differentConsole || sameList(selectedGroups, previous.groups)) setSelectedGroups(item.groups);
    if (differentConsole || sameList(permissions, previous.permissions)) setPermissions(item.permissions);
    previousServer.current = { consoleId: item.consoleId, name: item.name ?? '',
      approved: item.approved, speed: item.speedLimitMbps,
      groups: [...item.groups], permissions: [...item.permissions] };
  }, [item.consoleId, serverFields]);
  const removedGroups = selectedGroups.filter(id => !groups.some(group => group.id === id));
  const assignedGroups = groups.filter(group => selectedGroups.includes(group.id));
  const effectivePermissions = new Set([...permissions, ...assignedGroups.flatMap(group => group.permissions)]);
  const downloadWithoutBrowse = effectivePermissions.has('package.download') &&
    !effectivePermissions.has('catalog.read');
  // The badge describes saved server access, including inherited grants.
  // Draft switches do not tell us what the console can currently request.
  const grants = item.effectivePermissions;
  const canDownload = item.approved && !item.revoked && Array.isArray(grants) &&
    grants.includes('catalog.read') && grants.includes('package.download');
  const access = item.revoked ? 'Revoked' : !item.approved ? 'Waiting' :
    !Array.isArray(grants) ? 'Access unknown' :
    !grants.includes('catalog.read') ? 'No catalog access' :
    canDownload ? 'Downloads allowed' : 'Browse only';
  const invalidRate = !Number.isInteger(speed) || speed < 1 || speed > 10000;
  const invalidGroups = patch.groups !== undefined && removedGroups.length > 0;
  return <div className="list-card console-card">
    <button type="button" className="console-card-head" aria-expanded={expanded}
      aria-controls={panelId} onClick={() => setExpanded(open => !open)}>
      <strong className="console-card-id" title={item.consoleId}><UnsavedMark changed={dirty} />{item.name || shortConsoleId(item.consoleId)}</strong>
      <span className={`status-pill${canDownload ? ' status-ok' : ''}`}>
        {access}</span>
    </button>
    <div id={panelId} className="console-disclosure" inert={!expanded}>
      <div className="console-disclosure-clip">
    <div className="console-card-body" inert={item.revoked}>
      <small className="console-full-id">Console ID · {item.consoleId}</small>
      <label className="field"><span><UnsavedMark changed={name.trim() !== (item.name ?? '')} />Console name</span><input value={name} maxLength={80}
        placeholder="e.g. Living room PS5" onChange={event => setName(event.target.value)} /></label>
      <div className="console-bandwidth">
        <label className="field"><span><UnsavedMark changed={speed !== item.speedLimitMbps} />Download limit</span>
          <span className="console-rate"><input type="number" min={1} max={10000}
            value={speed || ''} onChange={event => setSpeed(Number(event.target.value))} />
            <span>Mb/s</span></span>
        </label>
        <div className="console-presets" role="group" aria-label="Download limit presets">
          {[100, 250, 500, 750, 1000, 10000].map(limit => <button key={limit} type="button"
            aria-label={`${limit} Mb/s`} aria-pressed={speed === limit}
            onClick={() => setSpeed(limit)}>{limit} Mb/s</button>)}
        </div>
        {invalidRate && <small role="alert">Enter a whole number between 1 and 10,000 Mb/s.</small>}
      </div>
      <fieldset className="console-permissions">
        <legend>Direct console permissions</legend>
        <label className="permission-option">
          <ShieldCheck size={17} aria-hidden="true" />
          <span><strong><UnsavedMark changed={approved !== item.approved} />Approve store access</strong>
            <small>Allow this console to connect to the Store with its assigned permissions.</small></span>
          <input type="checkbox" role="switch" disabled={item.revoked} checked={approved}
            onChange={event => setApproved(event.target.checked)} />
        </label>
        {(['catalog.read', 'package.download'] as const).map(permission => {
          const browse = permission === 'catalog.read';
          const Icon = browse ? FolderOpen : Download;
          const inherited = assignedGroups.filter(group => group.permissions.includes(permission));
          return <label className="permission-option" key={permission}>
            <Icon size={17} aria-hidden="true" />
            <span><strong><UnsavedMark changed={permissions.includes(permission) !== item.permissions.includes(permission)} />{browse ? 'Browse catalog' : 'Download packages'}</strong>
              <small>{inherited.length ? `Granted by ${inherited.map(group => group.name).join(', ')} even when switched off here.` :
                browse ? 'View games in the Store.' : 'Download games from the catalog.'}</small></span>
            <input type="checkbox" role="switch" checked={permissions.includes(permission)}
              onChange={event => setPermissions(current => event.target.checked ?
                [...current, permission] : current.filter(value => value !== permission))} />
          </label>;
        })}
      </fieldset>
      {(groups.length > 0 || removedGroups.length > 0) && <fieldset className="console-permissions">
        <legend><UnsavedMark changed={patch.groups !== undefined} />Access groups</legend>
        {groups.map(group => <label className="permission-option" key={group.id}>
          <span>{group.name}</span>
          <input type="checkbox" checked={selectedGroups.includes(group.id)}
            disabled={selectedGroups.length >= 20 && !selectedGroups.includes(group.id)}
            onChange={event => setSelectedGroups(current => event.target.checked ?
              [...current, group.id] : current.filter(value => value !== group.id))} />
        </label>)}
        {removedGroups.map(id => <label className="permission-option" key={id}>
          <span>{id} (removed)</span>
          <input type="checkbox" checked onChange={() => setSelectedGroups(current => current.filter(value => value !== id))} />
        </label>)}
      </fieldset>}
    {invalidGroups && <p className="hint" role="alert">Uncheck removed groups before saving new assignments.</p>}
    {downloadWithoutBrowse && <p className="hint" role="alert">Download requires Browse. Enable Browse directly or through a group before saving.</p>}
    <div className="panel-actions"><button className="btn btn-primary btn-small"
      disabled={!dirty || busy || item.revoked || invalidGroups || downloadWithoutBrowse || invalidRate}
      onClick={() => save(patch)}>Save changes</button></div>
    </div>
      </div>
    </div>
  </div>;
}
