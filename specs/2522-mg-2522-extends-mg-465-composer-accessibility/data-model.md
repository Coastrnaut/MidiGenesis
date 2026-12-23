# Data Model: MG-2522

- **RegionLockState** (Qt-free): `protects` (bool), `full` (bool: aspect all), `words` (string, e.g. "locked by a region
  lock: Chorus is final"). Derived per note at name refresh; never stored.
- **Refusal announcement**: `kind` Edit or Approval, `level` assertive, `text` = reason + selected note words + next step.
  Kept only in the alert center's in-memory history (20 entries, MG-537); nothing persisted or logged.
