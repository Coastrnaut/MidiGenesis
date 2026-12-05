# Research: MG-578 SpecKit migration tooling

No external sources (no source-ID range assigned; the subject is the repository's own migration).

## D1 Baseline and activation data source

- Decision: `git show <rev>:.autonomy/ledger.json` at `2aa68f9` (baseline) and `de63700` (activation), with file overrides for tests.
- Rationale: the commits are the authoritative, immutable record; `baseline_check.py` already reads git blobs the same way; hosted CI uses `fetch-depth: 0`.
- Alternatives: commit a snapshot copy of the baseline ledger (duplicates 1 MB of data and could itself be edited); rejected.

## D2 Plan parsing independence

- Decision: a separate regex parser in the audit that also records which document each ID came from.
- Rationale: `ledger.py validate` already uses `parse_spec()`; re-using it would make the audit unable to detect a parser regression that drops or merges IDs. Per-document attribution enables FR-002 (round-1 = 1..136, round-2 = 137..301, active = 302..581), which the concatenated parser cannot check.
- Alternatives: import `ledger.parse_spec`; rejected for the reason above.

## D3 Allowed historical differences

- Decision: MG-301 and "state changed + evidence strictly extended" records may differ, identity fields never; every allowed difference printed.
- Rationale: matches the lead's instruction and the spec clarification; keeps the audit useful after MG-301 and later reconciliation work without silently accepting edits.
- Alternatives: freeze all 301 (would break legitimately when MG-301 is recorded); ignore progress fields entirely (would accept a hidden status reset).

## D4 Round 3 comparison split

- Decision: activation ledger vs current manifest = exact equality except documented free-text wording edits (FR-015, MG-316 at 51e085d); current ledger vs manifest = identity fields only; current ledger vs plan = predecessors, slug, scope (plus name, phase, acceptance as a bonus).
- Rationale: proves the append happened once and correctly, without freezing Round 3 progress.

## D5 Validator change coverage

- Finding: `test_ledger.py` covered contiguity to 581 and the MG-302 predecessor, but not (a) the 16 Round 3 `REAL_GATES` entries vs ledger records, (b) the four new `NON_MOCK_KINDS` (`real-desktop`, `real-performance`, `real-recovery`, `real-midi-device`), (c) the cumulative owner-review title, (d) the `ROUND2_SPEC` concatenation order. `baseline_check.py`'s changed `active` range (137..301) is covered by `governance.baseline_report --check-stale`.
- Decision: add tests for (a)-(c) in the new test module; (d) is covered by the audit's per-document attribution.
