# Research: MG-398 Context inspector

Sources S722 (new) and S382 (already registered); note docs/round3/research/context-inspector.md.

- Decision: one inspector whose content follows the current selection (notes, else range, else active track).
  Rationale: S722 (Logic Pro Inspector help) - the inspector's parameters change with what is selected and which
  working area has focus, covering region and track parameters in one place. Alternatives: separate track/note/range
  panels (more docks, duplicates the track manager).
- Decision: the inspector reads the window's single shared selection; it holds none of its own. Rationale: one
  selection across views (AutoCreator section 4; MG-434/419). Alternative: a private selection synced by signals
  (two sources of truth).
- Decision: edits are explicit Apply gestures, each one document step through the workspace commit path; lock checks
  happen in the Qt-free operation (reason with the lock) and again in the workspace service. Alternative: live
  edit-as-you-type (many versions per value, violates one gesture = one commit).
- Decision: lock state as text in every row ("Locked"), never colour alone (WCAG 2.2 use of colour, already registered
  as Round 3 accessibility guidance).
