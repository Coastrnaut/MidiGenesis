# Research: MG-797 (E36)

Measured on the slot build 2026-12-06 (`midigenesis_ws studio toolsafety ... --json`).

- Decision: one `propose-only --role all` call per seed instead of one call per role. Rationale: the report lists
  every probed role, its steps and the skipped roles with reasons; per-role calls give the same steps (checked for
  `lead_composer`: 10 steps). Alternative: 17 calls per seed (no extra information).
- Decision: limits scripts are one case each. Rationale: `studio toolsafety limits` runs 8 adversarial and 5 benign
  scripts on the shared tool loop, quota host and shared budget with no role parameter. Alternative: multiply by roles
  (would count the same run 17 times).
- Decision: audit findings count as subset violations. Rationale: the audit fails on an open schema or a mutating or
  oversized role subset, which is the entry's "tools outside the role subset" at the census level.
- Decision: exit 5 of audit or limits is a verdict. Rationale: contracts of MG-692 and MG-704; a result object may be
  absent, so findings are then counted from the message ("N finding(s)" / "N failure(s)").
- Decision: seeds 20261203..05 on every command; determinism compares report content sha256 and per-case outcomes.
  Measured: identical content for two seeds on all three commands.
- Decision: a report without `is_mock` true and `cost_usd` 0 (propose-only, limits) makes the census not_estimable.
