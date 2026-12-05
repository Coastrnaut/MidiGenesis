# Implementation Plan: MG-578 SpecKit migration tooling

**Branch**: `worktree-agent-aa980e6dbede9b31c` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The Round 3 migration (archive of the Round 2 plan, 280 appended pending records, provenance manifest, validator
updates) landed in the owner's activation commit `de63700` on baseline `2aa68f9`. This feature backfills the Spec Kit
workflow for it and adds a permanent, executable audit: `scripts/round3_migration_check.py` (standard library only)
compares the live ledger with the baseline and activation ledgers read from git, the append manifest and an
independent parse of the three plan documents, then runs the existing round-1 digest check and ledger validator. A
unit/negative test module (`tests/scripts/test_round3_migration.py`) exercises the pure audit function on in-memory
copies (tampered historical record, duplicate/missing ID, re-appended manifest, reset status, plan drift, allowed
progress) and pins the activation commit's validator changes (Round 3 real-validation gates, new non-mock evidence
kinds, cumulative owner-review title). No ledger, manifest, CLAUDE.md, owner-review or digest edits.

Pre-implementation observation (read-only, 2026-11-30): the activation ledger's MG-001..MG-301 are canonical-JSON
identical to the baseline; MG-302..MG-581 at activation equal the 280 manifest entries; HEAD equals activation
(`git diff de63700 HEAD` empty). The audit turns this one-off observation into a regression check.

## Technical Context

**Language/Version**: Python 3.10+ standard library (development tool, run with `-I`); no C++ product change.
**Primary Dependencies**: none new; `git` on PATH (already required by `ledger.py` and `baseline_check.py`).
**Storage**: reads `.autonomy/ledger.json`, `docs/round3/ledger-append.json`, `docs/archive/autocreator-round1.md`, `docs/archive/autocreator-round2.md`, `autocreator.md`; git blobs at `2aa68f9` and `de63700`. Writes nothing.
**Testing**: CTest `governance.round3_migration` (live audit, `PASS_REGULAR_EXPRESSION "round3 migration: OK"`) and `governance.round3_migration_negative` (unittest module).
**Target Platform**: Windows x64 developer machine and hosted `windows-ci` (full-history checkout).
**Project Type**: native desktop application + CLI; this feature is governance tooling only.
**Performance Goals**: live audit < 30 s (SC-003); expected ~2 s (dominated by the two existing validators).
**Constraints**: read-only on tracked files; no network; independent plan parser (does not import `ledger.py` for the audit oracle, so a shared parser bug cannot hide itself); tests that touch `ledger.py` use temp copies via `MG_LEDGER_PATH`.
**Scale/Scope**: 581 records, 3 plan documents, 280 manifest entries.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: tests registered through CMake/CTest; Python is a dev tool like the other governance checks. |
| II Local-first, offline, deterministic | Pass: no network; deterministic over committed data and fixed revisions. `mg_core` untouched. |
| III Modular engines, safe integrations | Pass: no product code. |
| IV Verified MIDI correctness | Not applicable (no MIDI change). |
| V Test-first evidence | Pass: negative tests written first; red-phase log in `.autonomy/evidence/MG-578/`. |
| VI Honest claims | Pass: the audit reports allowed differences explicitly; implementation credited to `de63700`, not to this feature. |
| VII Provenance, license | Pass: no third-party content; provenance manifest treated as read-only. |
| Studio 2.0 rules | Pass: "Do not re-append the 280 entries" enforced as an executable check (FR-007). |

Re-check after design: unchanged, pass.

## Project Structure

```text
specs/578-mg-578-speckit-migration-tooling/   spec, plan, research, data-model, contracts/cli.md, quickstart, checklists, tasks
scripts/round3_migration_check.py              audit (CLI: check [--ledger P] [--manifest P] [--baseline-ledger P]
                                               [--activation-ledger P] [--plans R1 R2 ACTIVE] [--no-validators])
tests/scripts/test_round3_migration.py         negative/positive audit tests + ledger.py Round 3 change pins
tests/CMakeLists.txt                           governance.round3_migration, governance.round3_migration_negative
.autonomy/evidence/MG-578/                     red-phase log, targeted ctest logs, audit output
```

**Structure Decision**: Pure function `audit(ledger, manifest, baseline, activation, plans) -> Report` plus a thin CLI.
Negative tests call `audit()` in-process on deep copies (fast, no temp files for most cases) and the CLI once on temp
files to cover argument handling and exit codes. Validators (`baseline_check.py check`, `ledger.py validate`) are
invoked as subprocesses only for the live audit; `--no-validators` skips them for tampered temp copies, where they
would test unrelated invariants.

## Complexity Tracking

None.
