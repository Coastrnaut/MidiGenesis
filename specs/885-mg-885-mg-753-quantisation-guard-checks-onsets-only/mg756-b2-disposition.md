# MG-756 red-team finding B2: disposition after MG-885

MG-756 is gated; its `redteam-dispositions.md` stays as gated (governance.r6_spec_frozen_at_gate). This file records the later disposition of B2
(binding consumer rule excludes all 24 songs because note ends are off the grid), which the gated file lists as
"deferred: MG-885".

- **New disposition**: fixed by MG-885 (onset-only quantisation guard in the MG-753 checker; seam deviation 2,
  owner-approved 2026-12-06; branch feat/mg-885-785-seam-chain).
- **Result**: the seam metrics run the checker with quantisation guard version 2 (onsets only after the pre/1 snap).
  `core.r6_seam_metrics` shows 24 of 24 R6-004 songs `diagnostic_unquantised` under the version 1 guard and 0 under
  version 2. Seam reports state `cadence_quantisation_guard`, and the legacy `analyze --all` goldens are regenerated.
- **Where**: MG-885 (specs/885-*), seam deviation 2 in
  docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json.
