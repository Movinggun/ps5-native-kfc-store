import { useState, type ReactNode } from 'react';
import { PanelTop } from 'lucide-react';

export default function StorePreviewWorkspace({ previewOnly, preview, children }: {
  previewOnly: boolean; preview: ReactNode; children: ReactNode;
}) {
  const [pinned, setPinned] = useState(false);
  return <div className="store-preview-workspace">
    {!previewOnly && <div className="store-preview-tools">
      <button type="button" className="btn btn-soft btn-small" aria-expanded={pinned}
        aria-controls="store-preview-pane" onClick={() => setPinned(open => !open)}>
        <PanelTop size={15} aria-hidden="true" />{pinned ? 'Hide preview' : 'Show live preview'}
      </button>
    </div>}
    <div className={pinned && !previewOnly ? 'store-preview-stacked' : undefined}>
      <div id="store-preview-pane" hidden={!previewOnly && !pinned}>{preview}</div>
      <div className="store-preview-editor" hidden={previewOnly}>{children}</div>
    </div>
  </div>;
}
