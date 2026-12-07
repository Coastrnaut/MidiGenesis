# Research: E17 migration (MG-932)

Shared: MG-930 D1-D9, MG-931 E1-E2. E17 decisions (reversible lead decisions, 2026-12-07):

## F1. Seam-table core over recorded envelopes
- Decision: e17.cpp calls the MG-921 core functions (boundary rows, realisation checks, seed values) on the recorded
  snapshot/analyze envelopes and the SMF step file; a test shows the record equals `studio lab seam-table` for the same
  development plan, seed and mode. If the core API takes only a realisation (not envelopes), a thin adapter in e17.cpp
  maps envelopes to its inputs; the seam-table command file is not edited.
- Rationale: one implementation of the seam logic; old calls and the `--seed S` pin kept.
- Alternatives: run `lab seam-table` per seed with `--seeds S` (rejected: new argv, pinned assertion).

## F2. SEEDS override for development comparisons
- Decision: both sides use a development seed list (for example 9201..9202) via the override (old: module constant set
  by the oracle harness exactly as test_e17.py does; new: test-overrides). Only `overrides` may differ.
- Rationale: equiv run refuses registered seeds, and E17 refuses other seeds without the override.

## F3. Plan scan and variant set
- Decision: the plan scan reads docs/lab/reference/catalog/strategies.md transition-category engines exactly as
  transition_engines/plan_engines/plan_scan; the variant set check reads docs/lab/round6/e17-transition-variants/
  manifest.sha256 and plan hashes; both in e17.cpp. On a planted root these paths are planted copies.

## F4. Condition 9 keys
- Decision: key list from contracts/entry-e17.md; real captures on development plans include
  `seams.cadence_voice_separation` (lesson C21) and `realisation.notes_sha256`.
