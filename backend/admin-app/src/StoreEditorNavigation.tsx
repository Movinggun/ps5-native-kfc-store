import { Columns3, Gamepad2, History, Layers, Monitor } from 'lucide-react';

export type EditorTask = 'preview' | 'tabs' | 'sections' | 'placements' | 'history';

const tools = {
  preview: { label: 'Preview', icon: Monitor },
  tabs: { label: 'Arrange tabs', icon: Columns3 },
  sections: { label: 'Edit shelves', icon: Layers },
  placements: { label: 'Place games', icon: Gamepad2 },
  history: { label: 'Publishing & history', icon: History },
};

export default function StoreEditorNavigation({ task, onChange, flexible = false }: {
  task: EditorTask; onChange: (task: EditorTask) => void; flexible?: boolean;
}) {
  const available: EditorTask[] = ['preview', 'tabs', 'sections', flexible ? 'history' : 'placements'];
  return <div className="store-editor-navigation" role="group" aria-label="Layout editor tools">
    {available.map(id => {
      const { label, icon: Icon } = tools[id];
      return <button key={id} type="button" aria-pressed={id === task} onClick={() => onChange(id)}>
        <Icon size={16} aria-hidden="true" />{label}
      </button>;
    })}
  </div>;
}
