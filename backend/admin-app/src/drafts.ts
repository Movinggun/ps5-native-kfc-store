import { createContext, useContext, useLayoutEffect } from 'react';

// Track each mounted editor separately so saving one form cannot clear another.
export const DraftsContext = createContext<Set<symbol> | null>(null);

export function useUnsavedChanges(dirty: boolean) {
  const drafts = useContext(DraftsContext);
  useLayoutEffect(() => {
    if (!drafts || !dirty) return;
    const key = Symbol();
    drafts.add(key);
    return () => { drafts.delete(key); };
  }, [drafts, dirty]);
}
