# Implementation Plan: MG-3687 hook and lead occurrence lock

**Branch**: `feat/mg-3686-3687` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The work splits into these pieces:
- **Core.** One Qt-free module (`mgl/occurrence_lock`) makes a lock from an MG-3677 sidecar and checks it against a
  chain of MG-3677 joins.
- **CLI.** Two subcommands, `occurrences lock` and `occurrences lock-check`, are added to the existing `occurrences`
  command.
- **Review runner.** chart_review.py checks every candidate before scoring when the review plan names
  `occurrence_lock`. It does this through the product commands only: `midi-export --occurrences` with lineage,
  `occurrences join` and `occurrences lock-check`.

Nothing changes without a lock.

## Technical Context

**Language/Version**: C++20; the experiment Python (chart_review.py, review_evidence.py) as a thin caller.
**Primary Dependencies**: MG-3677 `occurrenceSidecar`, `joinTrace` and `tracesOf`; MG-3607 `identityAnchorsFromJson`;
the core JSON and sha256 helpers.
**Storage**: the lock file (JSON) at a path the caller names. The runner writes its sidecars and joins only into its
work folder.
**Testing**:
- a new core test `core.occurrence_lock` (synthetic sidecars and joins);
- a new CLI test `cli.occurrence_lock` (real chart fixture: export, morph, join, lock-check);
- a planted runner case in `cli.chart_review` or the review tests.

The existing occurrence, review, experiment and morph tests must stay green.
**Target Platform**: Windows primary; Linux and macOS through the same code.
**Project Type**: CLI plus core library.
**Performance Goals**: when a lock is named, each candidate step costs one extra export and one join, plus one
lock-check per candidate. Nothing extra runs without a lock.
**Constraints**:
- Qt-free core, offline and deterministic.
- No hashing in Python.
- No change to scores, rule functions or rule constants.
**Scale/Scope**: one module (~250 lines), two CLI subcommands, one runner hook and three tests.

## Constitution Check

- Qt-free core: pass. The module lives in src/mgl, which belongs to mg_core.
- Offline default: pass. No network or model call.
- Python only as a thin caller: pass. The runner calls the CLI and hashes nothing itself.
- Locks, transactional changes and approvals: pass. This adds an occurrence-level lock beside the track, chord and
  note locks.
- Historical hashes: pass. No fixture or golden output changes, and the rule hashes are unchanged (R6).

## Research decisions

- **R1 Notation.** Hooks are the sidecar's `logical_id` values (`mg.occurrence.id/1`). The anchors link records the
  MG-3607 file's sha256 and phrase ids. No third notation.
  - Rejected: locking by tick span, which would be a new notation and would drift under morphs.
- **R2 What counts as a change.** A join occurrence whose `logical_before` is locked counts, whatever its kind
  (changed, trimmed, reverted or removed). An added note has no `logical_before`.
- **R3 Chain of joins.** Bundles apply steps one after another, and midi ids are positional. So each step is joined
  against the previous step's sidecar, and logical ids carry along the lineage. lock-check takes the joins in order:
  - the first join's `before_sha256` must equal the lock's `sidecar_sha256`;
  - each later join's `before_sha256` must equal the previous join's `after_sha256`;
  - otherwise the result is `chart.lock.stale`.
  - Rejected: one lineage over all the step traces, because midi ids shift between steps.
- **R4 The lead lane.** The lead is validated against the sidecar's lane names and recorded. Locking applies to the
  named hooks only. Each hook must be in the lead lane. When a named anchors phrase has role "quote" (a hook quote), hooks
  may sit in any lane. Phrase lanes are chart lane codes while sidecar lanes are track names, so the lock never maps
  between them: that would be a third notation.
- **R5 Steps without a trace.** When a step's chart bytes are unchanged, the runner carries the sidecar forward. When
  they changed but no trace exists, the candidate is refused with `chart.lock.untraced`. The lock cannot vouch for it.
- **R6 No rule-hash moves.** The runner hook lives in chart_review.py. Only `plan_scopes` gains one allowed key in
  review_evidence.py, and `plan_scopes` is not one of the rule functions accept.py hashes (`rule_table`). The rule code
  hashes and `constants_sha256` stay the same. The informational file hash of review_evidence.py changes, as it does with
  any edit.
- **R7 Pin.** The plan field is `occurrence_lock: {path, sha256}`. The runner checks the file's sha256 with the
  existing `ev.file_hash` helper (review-serve), never hashlib. A mismatch is refused as a stale input.
- **R8 Placement in evaluate.** After each step (applied or cached) and after a lane replace, the runner records
  (previous sidecar, trace, new chart). Then, right before `runner.score`, it runs one `lock-check` over all the joins.
- **R9 The base sidecar.** It is the review's base chart, exported once per run with the runner's credit. A lock made
  from a different export fails the chain check as `chart.lock.stale`.

## Data model

- **Lock** `mg.chart.occurrence-lock/1`: {schema, id_scheme, sidecar_sha256, lead, hooks: [{logical_id, lane}] (sorted
  by logical_id, unique, at least one), anchors: null | {sha256, phrases: [id...] (sorted)}}.
- **Lock check** `mg.chart.lock-check/1`: {schema, lock_sha256, status pass|refused, code (null when pass), joins
  (count), changed: [{logical_id, kind, occurrence_id, lane, section}] (join order)}.

## Project structure

```text
include/midigenesis/mgl/occurrence_lock.h      new
src/mgl/occurrence_lock.cpp                    new
src/cli/main.cpp                               occurrences lock | lock-check
tests/core_standalone/occurrence_lock_check.cpp  new (core.occurrence_lock)
tests/cli/occurrence_lock.cmake                new (cli.occurrence_lock)
scripts/experiments/review/chart_review.py     lock hook in Runner and evaluate
scripts/experiments/review/review_evidence.py  plan_scopes: occurrence_lock key
docs/cli/README.md                             section
```

## Phase 0/1 artifacts (backfilled 2026-12-18)

[research.md](research.md) (index of R1-R9 and the 12-18 clarifications), [data-model.md](data-model.md),
[contracts/lock.md](contracts/lock.md), [quickstart.md](quickstart.md). Constitution re-check: unchanged, pass.
