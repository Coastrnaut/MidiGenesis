# Data Model: MG-4688

No stored data changes.

- **LockStep** (`include/midigenesis/workspace/lock_rule.h:29`): `Edit`, `LockChange`, `PlanCompile`, `GoingBack`
  (person, no override: may change lock marks, locked content fixed), `GoingBackOverride` (command line with the override:
  today's going-back rule).
- **Going-back step**: kind restore, undo or redo; target version; caller (kind, nonInteractive, lockOverride).
  Validation order: actor → stale base → lock summary permission (not_permitted, lock_override_required) → locked
  content (`ws.service.locked`) → undo-stack top (`ws.service.undo`).
