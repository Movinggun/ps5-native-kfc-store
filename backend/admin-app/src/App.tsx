import { useEffect, useMemo, useRef, useState } from 'react';
import { Database, Gamepad2, LayoutDashboard, LoaderCircle, LogOut,
  RefreshCw, Save, Search, Server, ShieldCheck } from 'lucide-react';
import { api, clearToken, getToken, setToken } from './api';
import type { CatalogAdmin, CatalogGame, CatalogPackage, ScanStatus,
  SetupStatus, StoreConsole, StoreGroup } from './api';
import NativeStoreEditor from './NativeStoreEditor';

type Page = 'overview' | 'catalog' | 'native-store' | 'consoles';
const pages: Array<{ id: Page; title: string; icon: typeof Database }> = [
  { id: 'overview', title: 'Overview', icon: LayoutDashboard },
  { id: 'catalog', title: 'Catalog', icon: Gamepad2 },
  { id: 'native-store', title: 'Native Store', icon: Database },
  { id: 'consoles', title: 'Consoles', icon: ShieldCheck },
];
const message = (cause: unknown) => cause instanceof Error ? cause.message : 'Request failed.';
const gameArt = (game: CatalogGame, products: Map<string, string>) =>
  game.packages.map(pkg => products.get(pkg.id)).find(Boolean) || '';
const size = (bytes?: number) => !bytes ? 'Size unknown' :
  bytes >= 1073741824 ? `${(bytes / 1073741824).toFixed(1)} GB` :
    `${(bytes / 1048576).toFixed(1)} MB`;

export default function App() {
  const [tokenText, setTokenText] = useState('');
  const [signedIn, setSignedIn] = useState(false);
  const [page, setPage] = useState<Page>('overview');
  const [catalog, setCatalog] = useState<CatalogAdmin | null>(null);
  const [scan, setScan] = useState<ScanStatus | null>(null);
  const [setup, setSetup] = useState<SetupStatus | null>(null);
  const [consoles, setConsoles] = useState<StoreConsole[]>([]);
  const [groups, setGroups] = useState<{ revision: number; items: StoreGroup[] } | null>(null);
  const [error, setError] = useState('');
  const [notice, setNotice] = useState('');
  const [busy, setBusy] = useState(false);

  async function load() {
    const [nextCatalog, nextScan, nextConsoles, nextGroups, nextSetup] = await Promise.all([
      api.catalogAdmin(), api.scanStatus().catch(() => null), api.consoles(), api.groups(),
      api.setupStatus().catch(() => null),
    ]);
    setCatalog(nextCatalog); setScan(nextScan); setConsoles(nextConsoles.items);
    setGroups(nextGroups); setSetup(nextSetup); setSignedIn(true); setError('');
  }
  useEffect(() => {
    if (!getToken()) return;
    void load().catch(cause => {
      clearToken(); setSignedIn(false); setError(message(cause));
    });
  }, []);
  useEffect(() => {
    if (!signedIn || (scan?.status !== 'idle' && scan?.status !== 'scanning')) return;
    const timer = setInterval(() => {
      void load().catch(cause => setError(message(cause)));
    }, 3000);
    return () => clearInterval(timer);
  }, [signedIn, scan?.status]);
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
  function logout() {
    clearToken(); setSignedIn(false); setCatalog(null); setScan(null); setSetup(null);
    setConsoles([]); setGroups(null); setPage('overview'); setNotice('');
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
        {pages.map(item => <button className={`nav-item${page === item.id ? ' active' : ''}`}
          key={item.id} onClick={() => { setPage(item.id); setNotice(''); setError(''); }}>
          <item.icon size={18} />{item.title}</button>)}
      </nav>
      <div className="sidebar-bottom"><span>Self hosted · Native Store only</span><br />
        <button className="logout" onClick={logout}><LogOut size={14} /> Sign out</button></div>
    </aside>
    <div className="main-area"><header className="topbar">
      <div className="topbar-left"><span className="breadcrumb">ADMINISTRATION</span>
        <span className="breadcrumb-current">/ {title}</span></div>
      <div className="server-status"><span className="live-dot" /> {error ? 'CHECK SERVER' : 'LOCAL SERVER'}</div>
    </header>
      <main className="content">
        <div className="page-title-block"><div><span className="eyebrow">NATIVE STORE MANAGEMENT</span>
          <h1>{title}</h1><p>{page === 'native-store' ? 'Arrange tabs, shelves, artwork and the games they show.' :
            page === 'catalog' ? scan ? 'PKGs are found automatically in your configured folders.' :
              'Review the packages in your catalog file.' :
              page === 'consoles' ? 'Approve consoles and choose their download access.' :
                'Your catalog and Store at a glance.'}</p></div>
          {page !== 'native-store' && <button className="btn btn-soft btn-small" disabled={busy}
            onClick={() => void refresh()}><RefreshCw size={15} /> Refresh</button>}
        </div>
        <div className="admin-tabs" role="tablist" aria-label="Admin sections">
          {pages.map(item => <button key={item.id} role="tab" aria-selected={page === item.id}
            className={page === item.id ? 'selected' : ''}
            onClick={() => { setPage(item.id); setNotice(''); setError(''); }}>
            <item.icon size={15} /> {item.title}</button>)}
        </div>
        {error && <div className="alert" role="alert">{error}</div>}
        {notice && <div className="notice" role="status">{notice}</div>}
        {page === 'overview' && <Overview catalog={catalog} scan={scan} setup={setup} consoles={consoles}
          onScan={async () => { setBusy(true); setError(''); try {
            const result = await api.scan(); await load();
            setNotice(`Scan complete: ${result.indexed} indexed, ${result.errors} errors.`);
          } catch (cause) { setError(message(cause)); } finally { setBusy(false); } }}
          busy={busy} onPage={setPage} />}
        {page === 'catalog' && catalog && <Catalog catalog={catalog} scanEnabled={scan !== null}
          refresh={refresh} reportError={setError} reportNotice={setNotice} />}
        {page === 'native-store' && <NativeStoreEditor />}
        {page === 'consoles' && <ConsoleAccess consoles={consoles} groups={groups}
          refresh={refresh} reportError={setError} reportNotice={setNotice} />}
      </main>
    </div>
  </div>;
}

function Overview({ catalog, scan, setup, consoles, onScan, busy, onPage }: {
  catalog: CatalogAdmin | null; scan: ScanStatus | null; setup: SetupStatus | null;
  consoles: StoreConsole[];
  onScan: () => Promise<void>; busy: boolean; onPage: (page: Page) => void;
}) {
  const games = catalog?.catalog.games || [];
  const packages = games.reduce((count, game) => count + game.packages.length, 0);
  const basePackages = games.reduce((count, game) =>
    count + game.packages.filter(item => item.type === 'base').length, 0);
  const missingBaseGames = scan?.status === 'ready' && packages > 0 && basePackages === 0;
  const foldersReady = setup?.directories.length && setup.directories.every(item => item.readable);
  const serverReady = !!foldersReady && !!setup?.origin.reachable;
  const scanProblem = !!setup?.scan && (setup.scan.status === 'error' ||
    !!setup.scan.errors || !!setup.scan.unavailableRoots || !!setup.scan.unreadableDirectories);
  return <div className="stack"><div className="metric-grid">
    {[['GAMES', games.length, 'Discovered titles'], ['PACKAGES', packages, 'Base games, updates and add-ons'],
      ['CONSOLES', consoles.length, `${consoles.filter(item => item.approved).length} approved`],
      ['CATALOG REVISION', catalog?.revision ?? '—', 'Latest published scan']].map(([label, value, detail]) =>
      <div className="metric-card" key={label}><span>{label}</span><strong>{value}</strong>
        <small>{detail}</small></div>)}
  </div><div className="surface-panel panel-pad"><div className="panel-heading">
      <div><span className="eyebrow">SETUP CHECK</span><h2>{serverReady ? scanProblem ?
          'Check your package scan' :
        missingBaseGames ? 'No base games found' :
        setup!.packages > 0 ? 'Ready for your PS5' :
          setup!.scan?.pending ? 'Waiting for packages to finish copying' :
            'Connected — add your packages' : 'Check your connection'}</h2>
        <p>{serverReady ? scanProblem ?
          'The server is reachable, but some packages or folders could not be scanned.' :
          missingBaseGames ?
            'The selected folders contain only updates or add-ons. Include a folder with base game PKGs so your PS5 Store has games to browse.' :
            'Your package folders and console address are reachable from this computer.' :
          'Review the folder and address checks below before opening the Store on your PS5.'}</p></div></div>
      {setup && <div className="setup-checks">
        <div><strong>PS5 server address</strong><code>{setup.publicOrigin}</code>
          <span>{setup.origin.reachable ? '✓ Server responds here' : `⚠ ${setup.origin.message}`}</span></div>
        {setup.directories.map(item => <div key={item.id}><strong>{item.id}</strong>
          <code>{item.path}</code><span>{item.readable ?
            `✓ Folder readable · ${item.pkgFilesHere ?? 0} PKGs at this level` :
            `⚠ ${item.message}`}</span></div>)}
        <div><strong>Catalog scan</strong><span>{setup.scan ?
          `${setup.scan.indexed} indexed · ${basePackages} base games · ${setup.scan.pending} settling · ${setup.scan.errors} errors` :
          'Automatic scanning is off'}</span>
          {setup.scan?.error && <small>{setup.scan.error}</small>}
          {setup.scan && setup.scan.pending > 0 &&
            <small>New files appear after copying finishes and the scanner sees them unchanged.</small>}</div>
      </div>}
    </div><div className="surface-panel panel-pad"><div className="panel-heading">
      <div><span className="eyebrow">MEDIA LIBRARY</span><h2>Package discovery</h2>
        <p>{scan ? 'Configured folders are scanned automatically. Use Rescan after adding packages.' :
          'Automatic scanning is disabled. Edit the catalog file to add packages.'}</p></div>
      {scan && <button className="btn btn-soft btn-small" onClick={() => void onScan()} disabled={busy}>
        <RefreshCw size={15} /> Rescan folders</button>}</div>
      <div className="metric-grid" style={{ marginTop: 20, marginBottom: 0 }}>
        {[['STATUS', scan?.status || 'Unavailable'], ['INDEXED', scan?.indexed ?? '—'],
          ['PENDING', scan?.pending ?? '—'], ['ERRORS', scan?.errors ?? '—']].map(([label, value]) =>
          <div className="metric-card" key={label}><span>{label}</span><strong>{value}</strong></div>)}
      </div>
    </div><div className="surface-panel panel-pad"><div className="panel-heading">
      <div><span className="eyebrow">QUICK ACTIONS</span><h2>Manage your Store</h2></div></div>
      <div className="panel-actions" style={{ marginTop: 16 }}>
        <button className="btn btn-soft" onClick={() => onPage('catalog')}><Gamepad2 size={16} /> Edit catalog</button>
        <button className="btn btn-soft" onClick={() => onPage('native-store')}><LayoutDashboard size={16} /> Edit layout</button>
        <button className="btn btn-soft" onClick={() => onPage('consoles')}><Server size={16} /> Manage consoles</button>
      </div>
    </div></div>;
}

function Catalog({ catalog, scanEnabled, refresh, reportError, reportNotice }: {
  catalog: CatalogAdmin; scanEnabled: boolean; refresh: () => Promise<void>;
  reportError: (text: string) => void; reportNotice: (text: string) => void;
}) {
  const [query, setQuery] = useState('');
  const [selected, setSelected] = useState<CatalogGame | null>(null);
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
  const art = useMemo(() => new Map<string, string>(), []);
  const [artMap, setArtMap] = useState<Map<string, string>>(art);
  useEffect(() => {
    if (!selected) return;
    const close = (event: KeyboardEvent) => {
      if (event.key === 'Escape') { setSelected(null); setPackageEdit(null); }
    };
    document.addEventListener('keydown', close);
    document.getElementById('catalog-editor')?.focus();
    return () => document.removeEventListener('keydown', close);
  }, [selected?.id]);
  useEffect(() => { let live = true; void api.nativeStoreLayout().then(result => {
    if (live) setArtMap(new Map(result.products.filter(product => product.packageId)
      .map(product => [product.packageId!, product.coverUrl || product.tileUrl])));
  }).catch(() => {}); return () => { live = false; }; }, [catalog.revision]);
  const games = catalog.catalog.games.filter(game => !query ||
    `${game.title} ${game.id} ${game.packages.map(pkg => pkg.title).join(' ')}`
      .toLowerCase().includes(query.toLowerCase()));
  function open(game: CatalogGame) {
    setSelected(game); setPackageEdit(null); setTitle(game.title);
    setDescription(game.description || ''); setGenres((game.genres || []).join(', '));
    setHidden(!!game.hidden); setCoverDirectory(game.cover?.directory || '');
    setCoverFile(game.cover?.file || ''); setHeroDirectory(game.hero?.directory || '');
    setHeroFile(game.hero?.file || '');
  }
  async function saveGame(event: React.FormEvent) {
    event.preventDefault(); if (!selected) return;
    setBusy(true); reportError('');
    try {
      const updated = structuredClone(catalog.catalog);
      const game = updated.games.find(item => item.id === selected.id);
      if (!game) throw new Error('Game is no longer in the catalog.');
      game.title = title.trim(); game.description = description.trim();
      game.genres = genres.split(',').map(item => item.trim()).filter(Boolean);
      game.hidden = hidden;
      const detected = catalog.detected?.games.find(item => item.id === selected.id);
      game.cover = coverDirectory && coverFile.trim() ?
        { directory: coverDirectory, file: coverFile.trim() } : detected?.cover ?? selected.cover ?? null;
      game.hero = heroDirectory && heroFile.trim() ?
        { directory: heroDirectory, file: heroFile.trim() } : detected?.hero ?? selected.hero ?? null;
      await api.updateCatalog(catalog.revision, updated);
      await refresh(); setSelected(null); reportNotice(`${game.title} saved.`);
    } catch (cause) { reportError(message(cause)); } finally { setBusy(false); }
  }
  function openPackage(pkg: CatalogPackage, game: CatalogGame) {
    setPackageEdit(pkg); setPkgType(pkg.type); setPkgTitle(pkg.title);
    setPkgGameId(game.id);
    requestAnimationFrame(() => document.getElementById('package-editor')?.scrollIntoView({ block: 'nearest' }));
  }
  async function savePackage(event: React.FormEvent) {
    event.preventDefault(); if (!packageEdit) return;
    setBusy(true); reportError('');
    try {
      await api.updatePackage(packageEdit.id, { type: pkgType, title: pkgTitle.trim(), gameId: pkgGameId.trim() });
      await refresh(); setPackageEdit(null); setSelected(null);
      reportNotice('Package correction saved.');
    } catch (cause) { reportError(message(cause)); } finally { setBusy(false); }
  }
  return <div className="stack">
    <div className="toolbar"><span className="muted">{games.length} of {catalog.catalog.games.length} games</span>
      <label><Search size={16} /> <input type="search" placeholder="Search games or packages"
        value={query} onChange={event => setQuery(event.target.value)} /></label></div>
    <div className="surface-panel"><div className="panel-pad panel-heading"><div>
      <span className="eyebrow">CATALOG</span><h2>Discovered games</h2>
      <p>{scanEnabled ? 'Titles and packages from your configured media folders.' :
        'Titles and packages from your catalog file.'}</p></div></div>
      <div className="table-scroll"><table><thead><tr><th>GAME</th><th>PACKAGES</th><th>STATUS</th><th></th></tr></thead>
        <tbody>{games.map(game => <tr key={game.id}><td><div className="table-game">
          {gameArt(game, artMap) && <img src={gameArt(game, artMap)} alt="" />}
          <div><strong>{game.title}</strong><small>{game.id}</small></div></div></td>
          <td>{game.packages.length}</td><td><span className={`status-pill${game.hidden ? '' : ' status-ok'}`}>
            {game.hidden ? 'Hidden' : 'Visible'}</span></td><td>
            <button className="table-action" onClick={() => open(game)}>Edit game</button></td></tr>)}</tbody>
      </table>{!games.length && <div className="empty">No matching games.</div>}</div></div>
    {selected && <div className="editor-overlay" onMouseDown={event => {
      if (event.target === event.currentTarget) { setSelected(null); setPackageEdit(null); }
    }}><div className="surface-panel panel-pad editor-dialog" id="catalog-editor"
      role="dialog" aria-modal="true" aria-label={`Edit ${selected.title}`} tabIndex={-1}>
      <div className="panel-heading"><div>
      <span className="eyebrow">GAME DETAILS</span><h2>{selected.title}</h2>
      <p>Changes to game metadata appear in the next Store catalog load.</p></div>
      <button className="btn btn-soft btn-small" onClick={() => { setSelected(null); setPackageEdit(null); }}>Close</button></div>
      <form onSubmit={event => void saveGame(event)} className="stack" style={{ marginTop: 18 }}>
        <div className="form-grid"><label className="field"><span>Game title</span><input value={title} required
          onChange={event => setTitle(event.target.value)} /></label>
          <label className="field"><span>Genres, separated by commas</span><input value={genres}
            onChange={event => setGenres(event.target.value)} /></label></div>
        <label className="field"><span>Description</span><textarea value={description}
          onChange={event => setDescription(event.target.value)} /></label>
        <label className="check-line"><input type="checkbox" checked={hidden}
          onChange={event => setHidden(event.target.checked)} /> Hide this game from the Store</label>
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
        <div className="panel-actions"><button className="btn btn-primary btn-small" disabled={busy} type="submit">
          <Save size={15} /> Save game</button></div>
      </form>
      <div className="toolbar"><h3>Packages</h3><span className="muted">{selected.packages.length} detected</span></div>
      <div className="list-grid">{selected.packages.map(pkg => <div className="list-card" key={pkg.id}>
        <h3>{pkg.title}</h3><small>{pkg.type.toUpperCase()} · {pkg.platform || 'PS5'} · {size(pkg.sizeBytes)}</small>
        <div className="panel-actions" style={{ marginTop: 12 }}><button className="btn btn-soft btn-small"
          onClick={() => openPackage(pkg, selected)}>Correct package</button></div></div>)}</div>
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
        <div className="panel-actions"><button className="btn btn-primary btn-small" disabled={busy} type="submit">Save package</button>
          <button className="btn btn-soft btn-small" type="button" onClick={() => setPackageEdit(null)}>Cancel</button></div>
      </form>}
    </div></div>}
  </div>;
}

function ConsoleAccess({ consoles, groups, refresh, reportError, reportNotice }: {
  consoles: StoreConsole[]; groups: { revision: number; items: StoreGroup[] } | null;
  refresh: () => Promise<void>; reportError: (text: string) => void;
  reportNotice: (text: string) => void;
}) {
  const [draftGroups, setDraftGroups] = useState<StoreGroup[]>(groups?.items || []);
  const [busy, setBusy] = useState(false);
  useEffect(() => { setDraftGroups(groups?.items || []); }, [groups]);
  async function saveConsole(consoleId: string, patch: Record<string, unknown>) {
    setBusy(true); reportError('');
    try { await api.updateConsole(consoleId, patch); await refresh(); reportNotice('Console access saved.'); }
    catch (cause) { reportError(message(cause)); } finally { setBusy(false); }
  }
  async function saveGroups() {
    if (!groups) return;
    setBusy(true); reportError('');
    try { await api.updateGroups(groups.revision, draftGroups); await refresh(); reportNotice('Groups saved.'); }
    catch (cause) { reportError(message(cause)); } finally { setBusy(false); }
  }
  function addGroup() {
    const used = new Set(draftGroups.map(item => item.id));
    let number = 1; while (used.has(`group-${number}`)) number++;
    setDraftGroups([...draftGroups, { id: `group-${number}`, name: `New group ${number}`, permissions: ['catalog.read'] }]);
  }
  return <div className="stack"><div className="surface-panel panel-pad"><div className="panel-heading"><div>
    <span className="eyebrow">DEVICE ACCESS</span><h2>Consoles</h2>
    <p>New consoles appear here when they connect to the Store.</p></div></div>
    <div className="list-grid" style={{ marginTop: 18 }}>{consoles.map(item =>
      <ConsoleCard key={item.consoleId} item={item} groups={draftGroups} busy={busy}
        save={patch => void saveConsole(item.consoleId, patch)} />)}
      {!consoles.length && <div className="empty">No consoles have connected yet.</div>}</div></div>
    <div className="surface-panel panel-pad"><div className="panel-heading"><div>
      <span className="eyebrow">ACCESS GROUPS</span><h2>Groups</h2>
      <p>Group permissions apply to consoles assigned above. A console needs Browse to connect; Download alone leaves it waiting.</p></div>
      <div className="panel-actions"><button className="btn btn-soft btn-small" onClick={addGroup}>Add group</button>
        <button className="btn btn-primary btn-small" disabled={busy} onClick={() => void saveGroups()}>Save groups</button></div></div>
      <div className="list-grid" style={{ marginTop: 18 }}>{draftGroups.map((group, index) =>
        <div className="list-card" key={group.id}><h3>{group.id}</h3>
          <label className="field"><span>Group name</span><input value={group.name}
            onChange={event => setDraftGroups(current => current.map((row, i) => i === index ?
              { ...row, name: event.target.value } : row))} /></label>
          <div className="checkbox-row">{(['catalog.read', 'package.download'] as const).map(permission =>
            <label key={permission}><input type="checkbox" checked={group.permissions.includes(permission)}
              onChange={event => setDraftGroups(current => current.map((row, i) => i === index ?
                { ...row, permissions: event.target.checked ? [...row.permissions, permission] :
                  row.permissions.filter(value => value !== permission) } : row))} />
              {permission === 'catalog.read' ? 'Browse catalog' : 'Download packages'}</label>)}</div>
          <button className="table-action" onClick={() => setDraftGroups(current => current.filter((_, i) => i !== index))}>Remove group</button>
        </div>)}</div></div>
  </div>;
}

function ConsoleCard({ item, groups, busy, save }: {
  item: StoreConsole; groups: StoreGroup[]; busy: boolean;
  save: (patch: Record<string, unknown>) => void;
}) {
  const [approved, setApproved] = useState(item.approved);
  const [speed, setSpeed] = useState(item.speedLimitMbps);
  const [selectedGroups, setSelectedGroups] = useState(item.groups);
  const [permissions, setPermissions] = useState(item.permissions);
  const serverFields = JSON.stringify([item.approved, item.speedLimitMbps,
    item.groups, item.permissions]);
  const previousServer = useRef({ consoleId: item.consoleId,
    approved: item.approved, speed: item.speedLimitMbps,
    groups: [...item.groups], permissions: [...item.permissions] });
  useEffect(() => {
    const previous = previousServer.current;
    const differentConsole = item.consoleId !== previous.consoleId;
    const sameList = (left: string[], right: string[]) =>
      left.length === right.length && left.every((value, index) => value === right[index]);
    // Refresh each untouched field without erasing edits during scan polling.
    if (differentConsole || approved === previous.approved) setApproved(item.approved);
    if (differentConsole || speed === previous.speed) setSpeed(item.speedLimitMbps);
    if (differentConsole || sameList(selectedGroups, previous.groups)) setSelectedGroups(item.groups);
    if (differentConsole || sameList(permissions, previous.permissions)) setPermissions(item.permissions);
    previousServer.current = { consoleId: item.consoleId,
      approved: item.approved, speed: item.speedLimitMbps,
      groups: [...item.groups], permissions: [...item.permissions] };
  }, [item.consoleId, serverFields]);
  const effectivePermissions = new Set(permissions);
  for (const group of groups)
    if (selectedGroups.includes(group.id))
      for (const permission of group.permissions) effectivePermissions.add(permission);
  const downloadWithoutBrowse = effectivePermissions.has('package.download') &&
    !effectivePermissions.has('catalog.read');
  return <div className="list-card"><h3>{item.consoleId.slice(0, 8)}…</h3>
    <small style={{ overflowWrap: 'anywhere' }}>{item.consoleId}</small>
    <p><span className={`status-pill${item.approved && !item.revoked ? ' status-ok' : ''}`}>
      {item.revoked ? 'Revoked' : item.approved ? 'Approved' : 'Waiting for approval'}</span></p>
    <label className="check-line"><input type="checkbox" disabled={item.revoked} checked={approved}
      onChange={event => setApproved(event.target.checked)} /> Approved</label>
    <label className="field"><span>Download speed (Mb/s)</span><input type="number" min={1} max={10000}
      value={speed} onChange={event => setSpeed(Number(event.target.value))} /></label>
    <div className="checkbox-row">{(['catalog.read', 'package.download'] as const).map(permission =>
      <label key={permission}><input type="checkbox" checked={permissions.includes(permission)}
        onChange={event => setPermissions(current => event.target.checked ?
          [...current, permission] : current.filter(value => value !== permission))} />
        {permission === 'catalog.read' ? 'Browse' : 'Download'}</label>)}</div>
    {groups.length > 0 && <label className="field"><span>Groups</span><select multiple value={selectedGroups}
      onChange={event => setSelectedGroups(Array.from(event.target.selectedOptions, option => option.value))}>
      {groups.map(group => <option key={group.id} value={group.id}>{group.name}</option>)}</select></label>}
    {downloadWithoutBrowse && <p className="hint" role="alert">Download requires Browse. Enable Browse directly or through a group before saving.</p>}
    <div className="panel-actions"><button className="btn btn-primary btn-small" disabled={busy || item.revoked || downloadWithoutBrowse}
      onClick={() => save({ approved, speedLimitMbps: speed, groups: selectedGroups, permissions })}>Save console</button></div>
  </div>;
}
