# Implementation Plan: MG-301 Final reconciliation

**Branch**: `301-mg-301-final-reconciliation` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/final_reconcile.py` (Python stdlib, run with `-I`, offline) reads the live repository state (archived
round-1 plan, `autocreator.md`, `.autonomy/ledger.json`, `specs/`, evidence files, local git history) and produces a
reconciliation with three commands:

- `verify [--require-complete]`: compute and print findings; exit 1 on any integrity error (or, with
  `--require-complete`, while any feature other than the owner-blocked MG-010/MG-135 is not passed).
- `write`: compute and write `docs/release/final-reconciliation.json` and `.md` (history pinned to HEAD).
- `check`: recompute with history pinned to the revision recorded in the committed JSON (must be an ancestor of
  HEAD), compare with the committed files, and scan commits after that revision for attribution/forbidden wording.

All commands accept `--root DIR` so the negative suite runs on synthetic temporary git repositories.

## Checks (requirement -> rule)

| Id | Rule | FR |
|---|---|---|
| R1 | Plan headings `#### MG-NNN` across `docs/archive/autocreator-round1.md` (001..136) and `docs/archive/autocreator-round2.md` (137..301): each exactly once in its own plan; table rows exactly once. Ledger records after MG-301 (Round 3, root `autocreator.md`) are reported as out of scope | FR-001 |
| R2 | Ledger IDs exactly once, in plan order, names equal plan names | FR-001 |
| R3 | Round 2: exactly one `specs/NNN-mg-NNN-*` directory per ID (round 1 counted, not required) | FR-002 |
| R4 | Pass: >=1 check, >=1 native-windows check, every exit 0, every log present with matching SHA-256, source revision exists in history (round 2: ancestor of the pinned revision) | FR-003 |
| R5 | Real sub-gate pass: >=1 evidence of a real kind, file present, digest matches | FR-004 |
| R6 | Defined real sub-gate on a passed feature marked not_applicable: note required | FR-004 |
| R7 | Mock labelled real: on a real pass, any evidence whose kind is not real, or whose path/kind/JSON fields mark mock/fake/simulated | FR-005 |
| R8 | Blocked features listed with blocker text; release hold statement; MG-135 must not be pass | FR-006 |
| R9 | History: commit count, tip; attribution trailers and forbidden wording in commit messages are errors | FR-007 |
| R10 | Next actions: pending features, owner sub-gates (pending/blocked), release authorization | FR-008 |

Result: `fail` (any error) / `incomplete` (no errors; pending features remain) / `complete`.

## Technical Context

**Language/Version**: Python 3.10+ stdlib

**Primary Dependencies**: local `git` (rev-parse, rev-list, log, cat-file, merge-base); imports constants from
`scripts/ledger.py` (`NON_MOCK_KINDS`, `REAL_GATES`) and term regexes from `scripts/quality_gate.py`

**Storage**: `docs/release/final-reconciliation.json`, `docs/release/final-reconciliation.md`

**Testing**: `governance.final_reconcile_negative` (synthetic temp repos), `governance.final_reconcile` (live verify)

**Target Platform**: Windows x64 native (CI checkout has full history, `fetch-depth: 0`)

**Project Type**: governance tooling

**Performance Goals**: verify < 60 s (hashes ~2,100 logs)

**Constraints**: no network, no tags/releases, never opens credential files, forbidden terms only as fragments,
never edits the ledger, no music-quality claim

**Scale/Scope**: 301 features, ~2,100 checks, ~150 commits

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: no build change; Python is a development oracle only |
| II Offline deterministic core | Pass: no core change; tool is offline and deterministic for a fixed revision |
| III Modular engines | Pass: reuses ledger/quality-gate constants instead of duplicating them |
| IV MIDI correctness | N/A |
| V Test-first | Pass: red log `.autonomy/evidence/MG-301/red-phase.log` before the tool exists |
| VI Honest quality | Pass: pending listed honestly; report states no music-quality claim |
| VII Provenance/privacy | Pass: no credential reads; report contains repository-relative paths only |

Post-design re-check: pass.

## Project Structure

```text
scripts/final_reconcile.py                    # new
tests/scripts/test_final_reconcile.py         # new negative suite
tests/CMakeLists.txt                          # + MG-301 block
docs/release/final-reconciliation.json        # generated
docs/release/final-reconciliation.md          # generated
.autonomy/evidence/MG-301/                    # red-phase and run logs
```

## Complexity Tracking

None.
