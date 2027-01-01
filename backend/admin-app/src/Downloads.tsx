import { useEffect, useMemo, useRef, useState } from 'react';
import { api, shortConsoleId } from './api';
import type { AdminInstall, StoreConsole } from './api';

const amount = (bytes: number) => bytes >= 1_000_000_000 ?
  `${(bytes / 1_000_000_000).toFixed(2)} GB` :
  `${(bytes / 1_000_000).toFixed(1)} MB`;

const rate = (bytesPerSecond: number) => {
  const mbps = bytesPerSecond / 1_000_000;
  return `${mbps.toFixed(mbps < 10 ? 2 : 1)} MB/s`;
};

const phaseLabel: Record<AdminInstall['phase'], string> = {
  queued: 'Queued', downloading: 'Downloading', submitted: 'Sent to PS5',
  failed: 'Failed', canceled: 'Canceled',
};

export default function Downloads({ consoles }: { consoles: StoreConsole[] }) {
  const consoleNames = useMemo(() => new Map(
    consoles.map(console => [console.consoleId, console.name])
  ), [consoles]);
  const [items, setItems] = useState<AdminInstall[]>([]);
  const [error, setError] = useState('');
  const [cancelError, setCancelError] = useState('');
  const [canceling, setCanceling] = useState<string[]>([]);
  const lastChange = useRef(0);

  async function cancelDownload({ id, name, consoleId }: AdminInstall) {
    const label = consoleNames.get(consoleId) || shortConsoleId(consoleId);
    if (!window.confirm(`Cancel the download of “${name}” for ${label}? This transfer cannot be resumed.`)) return;
    setCancelError('');
    setCanceling(current => [...current, id]);
    try {
      const { job } = await api.cancelInstall(id);
      lastChange.current++;
      setItems(current => current.map(item => item.id === id ? { ...item, ...job } : item));
    } catch (cause) {
      setCancelError(cause instanceof Error ? cause.message : 'Could not cancel download.');
    } finally {
      setCanceling(current => current.filter(value => value !== id));
    }
  }

  useEffect(() => {
    let live = true;
    let loading = false;
    async function refresh() {
      if (loading) return;
      loading = true;
      const version = lastChange.current;
      try {
        const result = await api.installs();
        if (live && version === lastChange.current) { setItems(result.items); setError(''); }
      } catch (cause) {
        if (live) setError(cause instanceof Error ? cause.message : 'Could not load downloads.');
      } finally { loading = false; }
    }
    void refresh();
    const timer = setInterval(() => void refresh(), 1000);
    return () => { live = false; clearInterval(timer); };
  }, []);

  const active = items.filter(item => item.phase === 'downloading').length;
  const waiting = items.filter(item => item.phase === 'queued').length;
  return <div className="surface-panel"><div className="panel-pad panel-heading">
    <div><span className="eyebrow">INSTALL QUEUE</span><h2>Package transfers</h2>
      <p>{active} downloading · {waiting} queued. Transfer rates are measured from
        unique package bytes served by this Store and update about once a second.</p></div>
  </div>
    {(error || cancelError) && <div className="alert" role="alert">{error || cancelError}</div>}
    {!items.length ? <div className="empty">No installs have been started from this Store.</div> :
      <div className="table-scroll"><table><thead><tr><th>PACKAGE</th><th>STATUS</th>
        <th>TRANSFERRED</th><th>SPEED</th><th>ACTION</th></tr></thead><tbody>
        {items.map(item => <tr key={item.id}><td>
          <div className="download-identity" title={[item.name, item.platform, consoleNames.get(item.consoleId), item.consoleId].filter(Boolean).join(' · ')}>
            <strong>{item.name}</strong>
            <small>{[item.platform, consoleNames.get(item.consoleId), shortConsoleId(item.consoleId)].filter(Boolean).join(' · ')}</small>
          </div>
        </td><td><span className={`status-pill${item.phase === 'submitted' ? ' status-ok' : ''}`}>
          {phaseLabel[item.phase] || item.phase}</span>{item.stalled &&
          <small className="download-attention">No recent progress</small>}{item.error &&
          <small className="download-attention">{item.error}</small>}</td>
          <td><span>{amount(item.bytes)} of {amount(item.total)}</span>
            <progress className="download-meter" max={100} value={item.progress}
              aria-label={`${item.name} transfer progress`} /></td>
          <td className="download-rate">{item.phase !== 'downloading' ? '—' :
            item.stalled ? '0 MB/s' : item.speedBytesPerSecond > 0 ?
              rate(item.speedBytesPerSecond) : 'Measuring…'}</td>
          <td>{item.canCancel && <button className="btn btn-soft btn-small"
            disabled={canceling.includes(item.id)} aria-label={`Cancel download of ${item.name}`}
            onClick={() => void cancelDownload(item)}>
            {canceling.includes(item.id) ? 'Canceling…' : 'Cancel'}
          </button>}</td></tr>)}
      </tbody></table></div>}
  </div>;
}
