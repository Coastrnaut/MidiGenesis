# MG-622 Anti-gaming guards: evidence

Branch `feat/mg-622-anti-gaming-guards`, base `d967bd4b`. Offline; no provider, no listening. All values are symbolic
metric readings, not judgements of musical quality.

| file | what |
|---|---|
| legacy-golden-prefeature.log | FNV-1a digests of evolve.search / evolve.rank / evolve.refine responses on fixed requests, recorded on the pre-feature code; `core.melody_guards` asserts `guards:false` reproduces them |
| red-phase.log | `melody_guards_check` against the header stub before implementation: 54 failures |
| melody_guards_check-release.log | the check after implementation: OK |
| sweep.log | full cookbook-style lead sweep (15 presets, 187 lead engines, seeds 1-3; "more is better" motif recurrence + stepwise objectives): guards on, top lead interval entropy >= 0.5 in 13 of 13 genres with a lead (0.506..0.568); guards off, below 0.5 in 13 of 13 (lsys_dragon_turns / lsys_koch_melody, 0.221..0.364) |
| lofi-i22.log | lofi_rain_study: melody-only search, guards off: winner `contour_flat`, MELODY B2 interval entropy 0.312, stepwise 0.932 (the i22 kind of gaming; gate fails); guards on: winner `phrase_sentence` 0.574 / 0.696; require_gate with BASS genes: stored winner passes `evaluate.gate`, B2 entropy 0.633 |
| fixture-hashes.md | before/after SHA-256 of the regenerated tool catalog and MCP interop expected files |
| ctest-release-targeted.log, ctest-release-regression.log | Release CTest runs (see notes) |
| core-*.log, ctest-core-release.log | Qt-free core Release build and tests |

Notes:
- In the full sweep the guarded top leads still carry the stepwise alarm (stepwise 0.81..0.90) because the caller's
  "more stepwise" objective takes precedence over the stepwise guard objective; the 0.75 ceiling is a soft alarm by
  the acceptance, so these are reported, not rejected.
- `ctest-release-regression.log`: 393 of 398 passed; the 5 failures (governance.ledger_validator,
  governance.round3/round4_migration_negative, governance.ledger_extend_negative, governance.handoff_negative) come from
  the Round 5 ledger extension on main (d967bd4b: the ledger now holds MG-612..MG-643) and touch no MG-622 file.
