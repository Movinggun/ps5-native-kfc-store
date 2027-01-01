export interface NativeStoreTab {
  id: string;
  label: string;
  visible: boolean;
}

export interface NativeStoreSection {
  key: string;
  title: string;
  visible: boolean;
  featuredProductId: string;
  headline: string;
  summary: string;
  artworkMode: 'auto' | 'campaign' | 'hero' | 'cover';
  pool: 'auto' | 'all' | 'base' | 'ps5' | 'ps4' | 'update' | 'dlc' | 'extras';
  pinnedProductIds: string[];
  excludedProductIds: string[];
  includeNew: boolean;
  limit: number | null;
}

export interface NativeStoreLayout {
  version: 1;
  tabs: NativeStoreTab[];
  sections: NativeStoreSection[];
}

export interface NativeStoreProduct {
  id: string;
  packageId?: string | null;
  name: string;
  kind: string;
  platforms: string[];
  coverUrl: string;
  heroUrl: string;
  campaignUrl: string;
  tileUrl: string;
  description: string;
}

export interface NativeStoreLayoutResponse {
  revision: number;
  updatedAt: number | null;
  activeSource: 'v1' | 'v2';
  layout: NativeStoreLayout;
  activeLayout?: NativeStoreLayout;
  activeLayoutSource?: 'v1-published' | 'v2-stock' | 'v1-fallback';
  defaults: NativeStoreLayout;
  products: NativeStoreProduct[];
  missingProductIds?: string[];
}

export interface NativeStoreLayoutHistory {
  currentRevision: number;
  items: Array<{ revision: number; updatedAt: number | null }>;
}

export interface NativeStorePreviewSlide {
  id: string;
  product: NativeStoreProduct;
  backgroundUrl: string;
  featureUrl: string;
  thumbnailUrl: string;
  headline: string;
  summary: string;
}

export interface NativeStorePreviewMediaSlot {
  url: string;
  width: number;
  height: number;
  offsetX: number;
  offsetY: number;
  focusable: boolean;
  group?: string | null;
  productId?: string;
}

export interface NativeStorePreviewTextSlot {
  text: string;
  width: number;
  height: number;
  offsetX: number;
  offsetY: number;
  group?: string | null;
}

export interface NativeStorePreviewTab {
  id: string;
  label: string;
  sections: Array<Pick<NativeStoreSection, 'key' | 'title' | 'headline' | 'summary' |
    'artworkMode' | 'pool' | 'includeNew' | 'limit' | 'excludedProductIds'> & {
    featured: NativeStoreProduct | null;
    pinned: NativeStoreProduct[];
    items: NativeStoreProduct[];
    type?: 'carousel' | 'banner' | 'shelf' | 'grid';
    slides?: NativeStorePreviewSlide[];
    cardRows?: Array<Array<{ productId?: string | null; label: string;
      url: string; offsetX: number; width: number }>>;
    mediaUrls?: string[];
    mediaSlots?: NativeStorePreviewMediaSlot[];
    textSlots?: NativeStorePreviewTextSlot[];
    canvasWidth?: number;
    canvasHeight?: number;
  }>;
}

export interface NativeStoreV2Section {
  id: string;
  type: 'hero' | 'banner' | 'shelf' | 'grid';
  title: string;
  headline: string;
  summary: string;
  visible: boolean;
  layout: { width: 'full' | 'half' | 'third';
    height: 'compact' | 'standard' | 'tall'; columns: number };
  featuredProductId: string;
  artworkMode: NativeStoreSection['artworkMode'];
  pool: NativeStoreSection['pool'];
  pinnedProductIds: string[];
  excludedProductIds: string[];
  includeNew: boolean;
  limit: number | null;
}

export interface NativeStoreV2Tab {
  id: string;
  label: string;
  visible: boolean;
  sections: NativeStoreV2Section[];
}

export interface NativeStoreV2Draft {
  version: 2;
  tabs: NativeStoreV2Tab[];
}

export interface NativeStoreV2DraftResponse {
  revision: number;
  updatedAt: number | null;
  layout: NativeStoreV2Draft;
  products: NativeStoreProduct[];
  nativeSupported: boolean;
  nativeCompatibility: NativeStoreV2Compatibility;
  v2TransportSupported: boolean;
  missingProductIds: string[];
}

export interface NativeStoreV2PreviewTab extends Omit<NativeStoreV2Tab, 'sections'> {
  sections: Array<NativeStoreV2Section & {
    featured: NativeStoreProduct | null;
    items: NativeStoreProduct[];
  }>;
}

export interface NativeStoreV2Compatibility {
  supported: boolean;
  reason: string;
}

export interface NativeStoreV2ActiveResponse {
  revision: number;
  updatedAt: number | null;
  layout: NativeStoreV2Draft;
  products: NativeStoreProduct[];
  tabs: NativeStoreV2PreviewTab[];
  v2TransportSupported: boolean;
  missingProductIds: string[];
}

const TOKEN_KEY = 'native_store_admin_token';
export const getToken = () => sessionStorage.getItem(TOKEN_KEY);
export const setToken = (token: string) => sessionStorage.setItem(TOKEN_KEY, token);
export const clearToken = () => sessionStorage.removeItem(TOKEN_KEY);

export class ApiError extends Error {
  constructor(message: string, public status: number) { super(message); }
}

async function request<T>(path: string, init: RequestInit = {}): Promise<T> {
  const token = getToken();
  const headers = new Headers(init.headers);
  if (token) headers.set('Authorization', `Bearer ${token}`);
  if (init.body) headers.set('Content-Type', 'application/json');
  const response = await fetch(path, { ...init, headers });
  const data: unknown = await response.json().catch(() => ({}));
  if (!response.ok) {
    const detail = data && typeof data === 'object' ? data as Record<string, unknown> : {};
    throw new ApiError(String(detail.error || detail.message || `Request failed (${response.status})`), response.status);
  }
  return data as T;
}

const json = (body: unknown) => JSON.stringify(body);
async function downloadCompatibilityReport(ps5Ip: string): Promise<{
  archive: Blob; availability: string;
}> {
  const token = getToken();
  const response = await fetch('/api/admin/compatibility-report', {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      ...(token ? { Authorization: `Bearer ${token}` } : {}),
    },
    body: json({ ps5Ip }),
  });
  if (!response.ok) {
    const detail: { error?: string } = await response.json().catch(() => ({}));
    throw new ApiError(detail.error || `Report failed (${response.status})`, response.status);
  }
  return { archive: await response.blob(),
    availability: response.headers.get('X-Native-Report-Status') || 'unknown' };
}
export const api = {
  adminLogin: (password: string) => request<{ token: string; expiresAt: string }>(
    '/api/admin/login', { method: 'POST', body: json({ password }) }),
  downloadCompatibilityReport,
  setupStatus: (signal?: AbortSignal) => request<SetupStatus>('/api/admin/setup/status', { signal }),
  sources: () => request<SourcesResponse>('/api/admin/sources'),
  updateSources: (revision: string, sources: Array<{ id?: string; path: string }>) =>
    request<{ revision: string; sources: PackageSource[]; scan: ScanStatus | null }>('/api/admin/sources',
      { method: 'PUT', body: json({ revision, sources }) }),
  listDirectories: (path: string) =>
    request<{ path: string; parent: string; entries: string[] }>('/api/admin/sources/list-directories',
      { method: 'POST', body: json({ path }) }),
  checkDirectory: (path: string, scanPackages = true) =>
    request<DirectoryCheckResult>('/api/admin/sources/check-directory',
      { method: 'POST', body: json({ path, scanPackages }) }),
  nativeStoreLayout: () => request<NativeStoreLayoutResponse>('/api/admin/native-store/layout'),
  nativeStoreLayoutHistory: () => request<NativeStoreLayoutHistory>('/api/admin/native-store/layout/history'),
  rollbackNativeStoreLayout: (nativeRevision: number, sourceRevision: number) =>
    request<Pick<NativeStoreLayoutResponse, 'revision' | 'updatedAt' | 'layout'>>(
      '/api/admin/native-store/layout/rollback',
      { method: 'POST', body: json({ nativeRevision, sourceRevision }) }),
  previewNativeStoreLayout: (layout: NativeStoreLayout) =>
    request<{ tabs: NativeStorePreviewTab[] }>('/api/admin/native-store/layout/preview',
      { method: 'POST', body: json({ layout }) }),
  updateNativeStoreLayout: (revision: number, layout: NativeStoreLayout) =>
    request<Pick<NativeStoreLayoutResponse, 'revision' | 'updatedAt' | 'layout'>>(
      '/api/admin/native-store/layout', { method: 'PUT', body: json({ revision, layout }) }),
  nativeStoreV2Draft: () => request<NativeStoreV2DraftResponse>('/api/admin/native-store/layout-v2/draft'),
  nativeStoreV2Active: () => request<NativeStoreV2ActiveResponse>('/api/admin/native-store/layout-v2/active'),
  nativeStoreV2ActiveHistory: () => request<NativeStoreLayoutHistory>('/api/admin/native-store/layout-v2/active/history'),
  publishNativeStoreV2Active: (draftRevision: number, activeRevision: number) =>
    request<Pick<NativeStoreV2ActiveResponse, 'revision' | 'updatedAt' | 'layout' | 'tabs'>>(
      '/api/admin/native-store/layout-v2/active/publish',
      { method: 'POST', body: json({ draftRevision, activeRevision }) }),
  rollbackNativeStoreV2Active: (activeRevision: number, sourceRevision: number) =>
    request<Pick<NativeStoreV2ActiveResponse, 'revision' | 'updatedAt' | 'layout' | 'tabs'>>(
      '/api/admin/native-store/layout-v2/active/rollback',
      { method: 'POST', body: json({ activeRevision, sourceRevision }) }),
  previewNativeStoreV2Draft: (layout: NativeStoreV2Draft) =>
    request<{ tabs: NativeStoreV2PreviewTab[]; nativeSupported: boolean;
      nativeCompatibility: NativeStoreV2Compatibility; v2TransportSupported: boolean }>(
      '/api/admin/native-store/layout-v2/draft/preview',
      { method: 'POST', body: json({ layout }) }),
  saveNativeStoreV2Draft: (revision: number, layout: NativeStoreV2Draft) =>
    request<Pick<NativeStoreV2DraftResponse, 'revision' | 'updatedAt' | 'layout' |
      'nativeSupported' | 'nativeCompatibility' | 'v2TransportSupported'>>(
      '/api/admin/native-store/layout-v2/draft',
      { method: 'PUT', body: json({ revision, layout }) }),
  publishNativeStoreV2Draft: (draftRevision: number, nativeRevision: number) =>
    request<Pick<NativeStoreLayoutResponse, 'revision' | 'updatedAt' | 'layout'> & { nativeSupported: true }>(
      '/api/admin/native-store/layout-v2/draft/publish',
      { method: 'POST', body: json({ draftRevision, nativeRevision }) }),
  scanStatus: () => request<ScanStatus>('/api/admin/scan'),
  scan: () => request<ScanStatus>('/api/admin/scan', { method: 'POST', body: json({}) }),
  catalogAdmin: () => request<CatalogAdmin>('/api/admin/catalog'),
  updateCatalog: (revision: number, catalog: CatalogManifest) =>
    request<{ revision: number }>('/api/admin/catalog', { method: 'PUT', body: json({ revision, catalog }) }),
  updatePackage: (id: string, patch: Record<string, unknown>) =>
    request<unknown>(`/api/admin/packages/${encodeURIComponent(id)}`, { method: 'PATCH', body: json(patch) }),
  consoles: () => request<{ items: StoreConsole[] }>('/api/admin/consoles'),
  cancelInstall: (id: string) => request<{ job: AdminInstall }>(
    `/api/admin/installs/${encodeURIComponent(id)}/cancel`, { method: 'POST', body: json({}) }),
  installs: () => request<{ items: AdminInstall[] }>('/api/admin/installs'),
  updateConsole: (id: string, patch: Record<string, unknown>) =>
    request<{ console: StoreConsole }>(`/api/admin/consoles/${encodeURIComponent(id)}`,
      { method: 'PATCH', body: json(patch) }),
  groups: () => request<{ revision: number; items: StoreGroup[] }>('/api/admin/groups'),
  updateGroups: (revision: number, items: StoreGroup[]) =>
    request<{ revision: number; items: StoreGroup[] }>('/api/admin/groups',
      { method: 'PUT', body: json({ revision, items }) }),
};

export interface ScanStatus {
  status: string;
  indexed: number;
  pending: number;
  skipped: number;
  errors: number;
  unavailableRoots?: number;
  unreadableDirectories?: number;
  error?: string;
  catalogRevision: number;
  startedAt?: string | null;
  finishedAt?: string | null;
}
export interface PackageSource {
  id: string;
  path: string;
  readable: boolean;
  pkgFilesHere?: number;
  message: string;
  indexedPackages?: number;
  ps5Packages?: number;
  ps4Packages?: number;
}
export interface SourcesResponse {
  revision: string;
  sources: PackageSource[];
  roots: string[];
  homeDirectory: string;
  platform: string;
  scanEnabled: boolean;
}
export interface DirectoryCheckResult {
  path: string;
  readable: boolean;
  pkgFilesHere?: number;
  pkgFilesTotal?: number;
  ps5Packages?: number;
  ps4Packages?: number;
  pkgFilesTruncated?: boolean;
  unreadableDirectories?: number;
  message: string;
}
export interface SetupStatus {
  publicOrigin: string;
  directories: PackageSource[];
  origin: { reachable: boolean; message: string };
  scan: ScanStatus | null;
  games: number;
  packages: number;
  ps5Packages?: number;
  ps4Packages?: number;
}
export interface CatalogPackage {
  id: string;
  minimumFirmware?: string;
  title: string;
  type: 'base' | 'update' | 'dlc';
  platform?: string;
  version?: string;
  sizeBytes?: number;
  contentId?: string;
  titleId?: string;
  file?: { directory: string; path: string };
}
export interface CatalogGame {
  id: string;
  title: string;
  platform?: string;
  description?: string;
  genres?: string[];
  hidden?: boolean;
  cover?: { directory: string; file: string } | null;
  hero?: { directory: string; file: string } | null;
  packages: CatalogPackage[];
}
export interface CatalogManifest { version: number; games: CatalogGame[] }
export interface CatalogAdmin {
  revision: number;
  catalog: CatalogManifest;
  detected: CatalogManifest | null;
  artworkRoots: string[];
}
export interface StoreConsole {
  name: string;
  consoleId: string;
  approved: boolean;
  revoked: boolean;
  speedLimitMbps: number;
  groups: string[];
  permissions: string[];
  effectivePermissions: string[];
  createdAt: string;
  lastSeenAt?: string | null;
}
export const shortConsoleId = (id: string) => id.length > 13 ? `${id.slice(0, 8)}…${id.slice(-4)}` : id;
export interface AdminInstall {
  id: string;
  consoleId: string;
  name: string;
  platform: string;
  phase: 'queued' | 'downloading' | 'submitted' | 'failed' | 'canceled';
  bytes: number;
  total: number;
  progress: number;
  speedBytesPerSecond: number;
  stalled: boolean;
  canCancel: boolean;
  error: string;
}
export interface StoreGroup {
  id: string;
  name: string;
  permissions: string[];
}
