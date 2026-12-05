# Implementation Plan: MG-612 Round 5 tooling bootstrap

**Branch**: `feat/mg-612-round5-bootstrap` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

## Summary

Archive the Round 4 AutoCreator byte for byte as `docs/archive/autocreator-round4.md`; write a Round 5 active
`autocreator.md` in the cumulative format that integrates the owner's 32-entry plan (`docs/round5/round5-plan.md`)
as its feature ledger (em dash headings). Generalize the MG-582 extend machinery in `scripts/ledger.py` to a
per-round configuration (`ROUND4`, `ROUND5`) so `extend --round 5` appends MG-612..MG-643 after MG-611, checked
against `docs/round5/ledger-append.json`, while `extend --round 4` keeps its behaviour. Add
`scripts/round5_migration_check.py`; point every Round 4 check at the Round 4 archive and bound its ledger scope to
MG-611; scope final reconciliation, handoff, owner review, evidence index, release readiness and research register
to the declared round. Negative suites run on temporary copies; the lead runs the one ledger write.

Pre-implementation observation (read-only, 2026-12-02, HEAD `149f07e4`): the live ledger holds MG-001..MG-611
(609 pass, 2 blocked) with `round2`/`round3`/`round4` blocks (round4: 581 + 29; MG-611 appended by `amend-round4`);
`autocreator.md` is the Round 4 plan (631 lines, same blob at 52df08b1 and 149f07e4); the owner's Round 5 plan
defines MG-612..MG-643 with hyphen headings. `ledger.declared_total` adds the Round 4 amendments to the largest block
total, so a `round5` block (611 + 32) would yield 644: it must add amendments only while `round4` is the newest block.
`round4_records` takes every plan entry after 581, so once Round 5 entries are in the plan it must stop at MG-610.

## Technical Context

**Language/Version**: Python 3.10+ standard library (run with `-I`); no C++ change.
**Primary Dependencies**: none new; `git` on PATH.
**Storage**: markdown plans and JSON; the ledger is written only by `extend`/`amend-round4` at `MG_LEDGER_PATH` or the repository ledger (never by this agent).
**Testing**: CTest governance tests; new `governance.round5_migration`, `governance.round5_migration_negative`, `governance.ledger_extend_round5_negative`; existing Round 4 suites updated.
**Target Platform**: Windows x64 dev host and hosted `windows-ci` (full history).
**Project Type**: governance tooling.
**Performance Goals**: live Round 5 audit < 60 s; negative suites within 600 s.
**Constraints**: never modify an existing record; atomic replace; refuse ambiguous input; no network.
**Scale/Scope**: 643 records, 5 plan documents, 32 appended records, ~10 checker scripts.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: tests registered in CMake/CTest; Python is a dev tool like other governance checks. |
| II Local-first, offline, deterministic | Pass: no network; deterministic over committed files and git revisions; `mg_core` untouched. |
| III Modular engines, safe integrations | Pass: no product code. |
| IV Verified MIDI correctness | Not applicable. |
| V Test-first, evidence-backed | Pass: red-phase log before implementation; negative suites for every changed rule. |
| VI Honest quality, no unsupported claims | Pass: no Round 5 product claims; extend simulated only. |
| VII Provenance, privacy, license | Pass: archive byte-identical; no personal paths or keys. |
| Studio 2.0 durability/human control | Not applicable; ledger writes stay serialized by the lead. |

Post-design re-check: unchanged (no new dependency, no product change).

## Design

### D1 Plan documents and ranges
`ledger.plan_docs()` = round 1, 2, 3 archives, round 4 archive (each archive skipped only if missing, for older
checkouts and fixtures), then `autocreator.md`. Ranges: 1-136, 137-301, 302-581, 582-611, 612-643.

### D2 Declared scope
`declared_total(d)`: the total (`baseline_count + new_count`) of the newest `round<N>` block; plus the Round 4
amendment records present only when that block is `round4`. Validator unchanged otherwise (ledger IDs = plan[:N]).
Owner review title: `Rounds 1–<max(3, newest round)>`.

### D3 Per-round extend
`ROUND4` keeps its values plus `round: 4`, `requires: None`, `amendments: ROUND4_AMENDMENTS`, `script`.
`ROUND5 = {round 5, first 612, last 643, baseline_count 611, plan autocreator.md, historical_plan
docs/archive/autocreator-round4.md, manifest docs/round5/ledger-append.json, owner_plan docs/round5/round5-plan.md,
format midigenesis.round5.ledger_append_provenance, requires "round4", scope_note}`; `ROUNDS = {4: ROUND4, 5: ROUND5}`.
`round_records(plan, prior_ids, cfg)` takes plan entries with `first <= n <= last`, minus the round's amendments;
`build_manifest(records, cfg)`; `plan_extend(d, plan, manifest, rev, cfg=ROUND4)` refuses: block present, any ID ≥
first, prior ≠ MG-001..MG-<baseline>, `requires` block missing, declared_total ≠ baseline; then the MG-582 checks
(IDs, predecessors, dependency lines, manifest header and records, validator, prior canonical equality).
`cmd_extend`: `--round` in ROUNDS else exit 2; messages name the round and its migration script.
`round4_records`/`build_manifest`/`plan_extend` keep their old call signatures (defaults to ROUND4).
`REAL_GATES["MG-642"]` = "approved real Claude and local Qwen song and album production run within a new owner
spend cap". `amend-round4` refuses once `round5` is declared.

### D4 Round 5 audit `scripts/round5_migration_check.py check [--ledger] [--manifest] [--plans R1 R2 R3 R4 ACTIVE] [--round5-plan P] [--round4-source P | --round4-source-rev REV] [--baseline-ledger P] [--no-validators]`
Reuses parsing helpers from `round3_migration_check` / `round4_migration_check` (Report, check_ids, parse_plan,
entry_blocks, normalize_owner, audit_historical). Checks: archive == `git show 52df08b1:autocreator.md` (newline
normalized); five docs define MG-001..MG-643 each in its range with dependency lines; active feature index one row
per Round 5 ID with matching names; active entries equal the owner plan (heading normalized) including phase;
owner plan has exactly 32 entries; manifest header 611/32/643 and pending records equal the plan identity; ledger
pre-extend (MG-001..MG-611, `round4` present, no `round5`) or extended (`round5` block fields, full commit id,
MG-001..MG-643, digest of the first 611 baseline records, `audit_historical(count=611)` with the earlier
allowances, Round 5 identity fields equal manifest and plan). Validators: `ledger.py validate`,
`round4_migration_check.py check --no-validators`, `round3_migration_check.py check --no-validators`.
Output `round5 migration: OK (<state>)` / `FAILED (N problems)`; exit 0/1/2.

### D5 Round 4 audit after activation
`DEFAULT_PLANS` fourth document: key `round4`, path the Round 4 archive when it exists, else `autocreator.md`.
`audit_ledger`: when the ledger declares `round5` and every record after MG-611 has a higher number, those records
are set aside (info line) before the MG-001..MG-611 checks. Test suite renamed plan key `active` → `round4`.

### D6 Other consumers
- `final_reconcile.py`: `plan4` = Round 4 archive if present, else `autocreator.md` if the Round 3 archive exists,
  else None; `plan5` = `autocreator.md` when the Round 4 archive exists. R1 home: ≥ 612 → plan5. Planned IDs: beyond
  `last`, defined once in plan4 or plan5 (the newest active ones). `round5` declared (after round4) → last = 643;
  rounds table adds round 5 (Round 4 row capped at 611), `spec_dirs.round5`; the Round 4 summary span is capped at
  MG-611. Rendering adds "round 5" spec directory counts. Report regenerated (`write`) because the Round 4 plan
  path in the rounds table changes.
- `handoff_check.py`: `check_round4` bounds Round 4 records to `round5.baseline_count` when declared; later
  records → `info:` line.
- `feature_evidence.py`: a round row ends at the next block's baseline when one exists (Round 4 = 582..611 once
  Round 5 is declared); unchanged before.
- `release_readiness.py`: `round5` area (MG-612..MG-643, owner gate MG-642) only when `round5` is declared.
- `research_check.py`: allowed IDs extend to MG-643 (`ROUND5`).
- `speckit_feature.py`: unchanged logic (active plan first, then standalone round plans); docstring notes Round 5.

### D7 Tests
- `tests/scripts/test_ledger_extend_round5.py` (new, `governance.ledger_extend_round5_negative`): CLI extend on a
  temp copy (611 → 643, prior canonical equality, field set, MG-642 gate, predecessors chain from MG-611, round5
  block, validate), re-run refused, dry-run no write, refusal writes nothing, unsupported round 6 → 2, manifest
  check/write; pure refusals (round5 block, Round 5 record present, prior incomplete/out of order, round4 missing,
  duplicate/missing/out-of-order IDs, unknown/later predecessor, missing dependency line, manifest record/header
  drift, never changes records); validator scope (611+round5 fails, 643 without round5 fails, declared total 643,
  not 644); binding (MG-613 from plan and ledger, same path); reports (owner review titles 1–4 / 1–5, evidence
  index row 4 = 582..611 and row 5, handoff clean in both states with info line, release readiness round5 area
  pending only after, final reconciliation both states with rounds [136,165,280,30,32]); amend-round4 refused after
  round5.
- `tests/scripts/test_round5_migration.py` (new, `governance.round5_migration_negative`): planted defects pre/post.
- Updated: `test_ledger_extend.py` (round 6 unsupported; planned range; Round 4 plan path),
  `test_round4_migration.py` (plan key), `test_research_check.py` if it pins the range.

## Project Structure

```text
autocreator.md                                 (Round 5 active plan, rewritten)
docs/archive/autocreator-round4.md             (new, byte-identical archive)
docs/round5/ledger-append.json                 (new provenance manifest)
docs/round5/migration.md                       (new activation note and lead command)
docs/release/final-reconciliation.{json,md}    (regenerated)
scripts/ledger.py, round5_migration_check.py (new), round4_migration_check.py, final_reconcile.py,
        handoff_check.py, feature_evidence.py, release_readiness.py, research_check.py, speckit_feature.py
tests/scripts/test_ledger_extend_round5.py (new), test_round5_migration.py (new), test_ledger_extend.py,
        test_round4_migration.py
tests/CMakeLists.txt                           (3 new tests, RUN_SERIAL list)
```

## Complexity Tracking

None: the per-round configuration replaces duplicated extend code; Round 4 call signatures stay compatible.
