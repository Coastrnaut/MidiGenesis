# Data model: MG-4720

One additive stored field (OD-4720-1): new plans write `run_options` into `run.json`.

- **RunResult** (added, in memory): `pinnedPilot` (int, 0 = none), `pinnedPurpose` (string), `pinnedCaps` (Json object with
  `usd_eq` and `cell_worst_usd_eq`, or null), `pinnedRunOptions` (Json `{jobs, cap_cells}` or null for an older plan).
- **Shown plan** (page memory): plan sha, pilot, jobs, cell cap (optional), run folder, whether the run options are pinned. Valid from a successful Plan until a
  box or the run folder changes. States: none -> shown (Plan ok) -> none (box or folder changed, or Plan refused).
- **Pinned plan** (`run.json`): its sha256 is what the approval names. New plans add
  `"run_options": {"jobs": <1..16>, "cap_cells": <int >= 1 or null>}`; plans made before this feature, and plans by
  `factory interleave` and `factory ask`, have no `run_options` and are never extended with it.
- **RunOptions** (added, in memory): `pinRunOptions`, `jobsGiven`, `capCellsGiven` (bool).
