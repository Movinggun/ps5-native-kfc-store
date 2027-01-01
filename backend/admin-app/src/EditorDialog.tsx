import { useLayoutEffect, useRef, type ReactNode } from 'react';

export default function EditorDialog({ label, onDismiss, children }: {
  label: string; onDismiss: () => void; children: ReactNode;
}) {
  const dialog = useRef<HTMLDialogElement>(null);
  useLayoutEffect(() => {
    const element = dialog.current!;
    element.showModal();
    return () => element.close();
  }, []);

  return <dialog className="editor-overlay" aria-label={label} ref={dialog}
    onCancel={event => { event.preventDefault(); onDismiss(); }}
    onMouseDown={event => { if (event.target === event.currentTarget) onDismiss(); }}>
    {children}
  </dialog>;
}
