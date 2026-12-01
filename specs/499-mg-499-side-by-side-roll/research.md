# Research: MG-499 Side-by-side roll

- Decision: a side-by-side comparison view with an accessible textual equivalent and keyboard navigation between
  differences. Rationale: S882 (VS Code, Staging and committing changes: the diff editor offers side-by-side and inline
  layouts, next/previous change navigation and an accessible diff viewer for screen readers). Here the textual
  equivalent is the MG-498 labelled change list and each roll's MG-530 accessible note list. Alternative: overlay only
  (rejected for this feature: MG-498 already provides it; side by side shows both complete versions).
- Decision: synchronize in ticks (musical grid), not seconds. Rationale: base and candidate share the musical grid
  even when tempo differs; the roll's axis is ticks. Alternative: seconds (rejected: bars would drift apart).
- Decision: the panel only requests promotion after a confirmation; the approval path commits (MG-454/MG-329).
  Rationale: one authority for song changes (constitution Studio 2.0). Alternative: commit from the panel (rejected:
  duplicates the approval path and its stale/lock checks).
