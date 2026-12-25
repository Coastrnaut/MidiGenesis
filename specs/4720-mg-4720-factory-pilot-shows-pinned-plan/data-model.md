# Data model: MG-4720

No stored format changes.

- **RunResult** (added, in memory): `pinnedPilot` (int, 0 = none), `pinnedPurpose` (string), `pinnedCaps` (Json object with
  `usd_eq` and `cell_worst_usd_eq`, or null).
- **Shown plan** (page memory): plan sha, pilot, jobs, cell cap (optional), run folder. Valid from a successful Plan until a
  box or the run folder changes. States: none -> shown (Plan ok) -> none (box or folder changed, or Plan refused).
- **Pinned plan** (`run.json`, unchanged): its sha256 is what the approval names.
