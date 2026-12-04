# Research: RP-167

## R1 State history source
- Decision: replay every commit on origin/main that touches `.autonomy/ledger.json` (`git log --format=%H %cI -- .autonomy/ledger.json`, oldest first) and diff per-feature (state, attempts, source_revision).
- Rationale: the ledger has no state-history field and `started_utc` is set for only 2 of 643 features.
- Alternatives: parse ledger commit subjects only (rejected: incomplete, free text).

## R2 Merge conflicts
- Decision: for each merge commit with two parents run `git merge-tree --write-tree --name-only --no-messages P1 P2`; exit code 1 means conflicts and the listed paths after the tree id are the conflicting files.
- Rationale: offline, exact three-way replay with the default strategy; history does not store conflict markers.
- Alternatives: search merge subjects for "conflict" (rejected: rarely written).

## R3 Second-gate cause classification
- Decision: keyword rules applied to the feature's ledger notes/divergence first, then to subjects of commits naming the feature between its first and last pass snapshot, precedence as in spec Clarifications.
- Keywords: usage-limit: "limit", "interrupted", "resume"; merge conflict: "conflict"; golden moved: "re-pin", "golden", "pin"; test failure: "fix(", "fail", "flaky", "ci"; unticked checklists: "checklist"; stale evidence: "stale", "spec edit", "spec/plan changed", "re-record", "byte-identical".
- Batch re-records: a ledger commit in which N features increment attempts together is one event; its members are listed.

## R4 Period and engineering filter
- Decision: whole origin/main history (starts 2026-11-30); research subjects excluded by prefix (spec Clarifications).

## R5 Gate wall time
- Decision: not measured here; RP-166 owns gate time. The report cites the number of distinct gate run ids in ledger checks as context only.
