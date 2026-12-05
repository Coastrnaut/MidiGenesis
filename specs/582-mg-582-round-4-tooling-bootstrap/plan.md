# Implementation Plan: MG-582 Round 4 tooling bootstrap

**Branch**: `worktree-agent-ab4a9f448d2cc5386` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Archive the Round 3 AutoCreator byte for byte as `docs/archive/autocreator-round3.md`; write a Round 4 active
`autocreator.md` that carries the cumulative rules still in force and integrates the owner's 29-entry plan
(`docs/round4/round4-plan.md`) as its feature ledger in the cumulative entry format (em dash headings). Teach the
ledger tool the four-document plan, a declared-scope validator rule and an `extend --round 4` command that appends
the 29 records from the plan, checked against a committed provenance manifest (`docs/round4/ledger-append.json`),
without touching any existing record. Add `scripts/round4_migration_check.py` (pre- and post-extend audit), point the
Round 3 audit and research review at the archive, and scope final reconciliation, handoff, owner review and
evidence index to the declared round. Negative suites run against temporary copies; the lead runs the one write.

Pre-implementation observation (read-only, 2026-12-01, HEAD `fbfda16b`): the live ledger holds MG-001..MG-581
(579 pass, 2 blocked) with `round2`/`round3` blocks; `autocreator.md` is the Round 3 plan (5206 lines); the
owner's Round 4 plan defines MG-582..MG-610 with hyphen headings; `ledger.py validate` requires ledger IDs to equal
all plan IDs, so activating the Round 4 plan without a scope rule would break it before the extend.

## Technical Context

**Language/Version**: Python 3.10+ standard library (dev tooling, run with `-I`); no C++ change.
**Primary Dependencies**: none new; `git` on PATH (already required).
**Storage**: reads/writes markdown plans and JSON (ledger only in `extend`, only at `MG_LEDGER_PATH` or the repository ledger, never written by this feature's agent).
**Testing**: CTest governance tests (unittest modules, `-I`); new `governance.round4_migration`, `governance.round4_migration_negative`, `governance.ledger_extend_negative`; existing suites updated.
**Target Platform**: Windows x64 dev host and hosted `windows-ci` (full history).
**Project Type**: governance tooling.
**Performance Goals**: live Round 4 audit < 60 s; negative suites within 600 s.
**Constraints**: never modify an existing record; atomic replace; refuse ambiguous input; no network.
**Scale/Scope**: 610 records, 4 plan documents, 29 appended records, ~10 checker scripts.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: tests registered in CMake/CTest; Python is a dev tool like other governance checks. |
| II Local-first, offline, deterministic | Pass: no network; deterministic over committed files and git revisions; `mg_core` untouched. |
| III Modular engines, safe integrations | Pass: no product code. |
| IV Verified MIDI correctness | Not applicable. |
| V Test-first, evidence-backed | Pass: red-phase log recorded before implementation; negative suites for every changed rule. |
| VI Honest quality, no unsupported claims | Pass: no Round 4 product claims; extend not run on the real ledger by the agent. |
| VII Provenance, privacy, license | Pass: archives preserved byte-identical; no personal paths or keys. |
| Studio 2.0 durability/human control | Not applicable (no workspace change); ledger writes stay serialized by the lead. |

## Design

### D1 Plan documents and ranges
`PLAN_DOCS = [(round1 archive, 1..136), (round2 archive, 137..301), (round3 archive, 302..581), (autocreator.md, 582..)]`.
`ledger.py parse_spec()` concatenates the four in order (the Round 3 archive is skipped only if missing, so old
checkouts and fixtures keep working). Active plan headings use `#### MG-xxx — Title` and `### Phase — Name`.

### D2 Declared scope (validator)
`declared_total(d)` = max(`baseline_count + new_count`) over `round<N>` blocks (no block: plan length).
`validate`: plan IDs contiguous from MG-001 and ≥ 581; `declared_total ≤ len(plan)`; ledger IDs == plan IDs[:declared_total]
(message `feature IDs must be exactly MG-001..MG-<declared> in order`); planned IDs beyond are reported by `summary`
as "planned, not appended". Dependency rule unchanged for ledger records.

### D3 `ledger.py extend --round 4 [--dry-run] [--baseline-rev REV] [--manifest P]`
1. Load ledger; refuse if `round4` exists or any ledger ID ≥ MG-582.
2. Refuse unless ledger IDs == MG-001..MG-581 == plan prefix and `declared_total == 581`.
3. Repository ledger only: refuse if the file differs from `git show HEAD:.autonomy/ledger.json` (byte compare after newline normalization).
4. `new = build_records(plan[581:])`; refuse unless IDs are MG-582..MG-610 contiguous, each with a dependency line, predecessors known and earlier.
5. Compare `new` with the manifest features (canonical JSON) and its header (`format`, counts); refuse on drift.
6. `before = [canon(r) for r in prior]`; `d2 = deepcopy(d)`; append; add `round4` block; run `validate(d2)`; check `canon(d2.features[i]) == before[i]` for i < 581; on any error print `REFUSED` lines and exit 1.
7. `--dry-run`: print summary only. Otherwise `save(d2)` (tmp + replace). Print `extended round 4: 29 records appended (MG-582..MG-610); 581 prior records unchanged`.
`extend --round 4 --write-manifest` / `--check-manifest` generate or verify the manifest from the plan (manifest counts and records only; no ledger write).

Record builder (shared with the manifest): fields in the Round 3 manifest order: id, name, phase, predecessors, slug,
spec_path `specs/NNN-<slug>`, scope, acceptance (trailing period stripped, as Round 3 stored them), state pending,
attempts 0, source_revision/started_utc/updated_utc null, checks/evidence/notes empty, blocker/divergence null,
real_validation (`REAL_GATES` → pending with scope, evidence [], note null; else not_applicable), next_action
"bind feature and execute actual SpecKit workflow".

### D4 Round 4 audit `scripts/round4_migration_check.py check [--ledger] [--manifest] [--plans R1 R2 R3 ACTIVE] [--round4-plan P] [--baseline-ledger P] [--no-validators]`
Independent parser (not importing `ledger.py` for the oracle). Checks: archive bytes == `git show fbfda16b:autocreator.md`
(`--round3-source P` override); four docs define MG-001..MG-610 each in its range; active entries equal
`docs/round4/round4-plan.md` (name, phase, dependency line, prompt block, post-gate) after heading normalization;
manifest header/records equal the plan; ledger state: pre-extend (581, no round4, prefix of plan) or post-extend
(round4 block fields, ledger 610, prior 581 vs baseline ledger from git at `baseline_revision` with digest and
Round 3 allowance rules reused from `round3_migration_check`, Round 4 identity fields equal manifest and plan,
Round 4 records never reset from pass). Then runs `ledger.py validate` and `round3_migration_check.py check --no-validators` unless `--no-validators`.

### D5 Round 3 audit
`DEFAULT_PLANS` = three archives; DOC key `active` renamed `round3`; ledger check audits the first 581 records;
records after MG-581 accepted only if the ledger declares `round4` (else `unexpected`).

### D6 Other consumers
- `final_reconcile.py`: `ROUND3_PLAN` = archive if present else `autocreator.md`; `ACTIVE4 = autocreator.md` when the archive exists. `round4` declared → last 610, rounds 1..4, `spec_dirs.round4`; undeclared → plan IDs > last in ACTIVE4 are "planned" (not R1 errors). Title stays `MG-580` scope label generalized to `MG-001..MG-<last>`.
- `handoff_check.py`: scope = round3 cumulative count (581) for H4/H5; later records → `info:`.
- `ledger.py render_owner_review`: title `Rounds 1–4` iff `round4` declared.
- `feature_evidence.py`: per-round table iff `round4` declared.
- `research_review_check.py` (+ its test): read the section-3 table from the Round 3 archive.
- `speckit_feature.py`: plan fallback (done during binding, covered by tests).
- `release_readiness.py`: generic over the ledger; add Round 4 REAL_GATES only through `ledger.py`; no change needed beyond tests in both states.

### D7 Tests
- `tests/scripts/test_ledger_extend.py` (new, `governance.ledger_extend_negative`): extend on temp copy (581→610, prior canonical equality, field set, real gates), re-run refused, dry-run no write, repository-ledger dirty refusal (unit test of the pure function `uncommitted_change(target, root, committed_text)`; tests never point the extend at the repository ledger), duplicate/unordered/missing IDs, unknown/later predecessor, missing dependency line, manifest drift and header drift (via temp plan/manifest overrides `MG_PLAN_DIR`/`--manifest`), validator scope rules (581 + round4 block fails, 610 without block fails), binding fallback, owner review title in both states, evidence index per-round table only when declared, post-extend checkers (validate, round3 audit, round4 audit, final reconciliation via a temp repository copy, handoff) pass on the simulated 610 ledger.
- `tests/scripts/test_round4_migration.py` (new, `governance.round4_migration_negative`): planted defects pre/post extend.
- Updated: `test_round3_migration.py`, `test_ledger.py`, `test_research_review_check.py`, `test_final_reconcile_round3.py` (archive variant), `handoff_check --self-test` unchanged.

## Project Structure

```text
autocreator.md                                 (Round 4 active plan, rewritten)
docs/archive/autocreator-round3.md             (new, byte-identical archive)
docs/round4/ledger-append.json                 (new provenance manifest)
docs/round4/migration.md                       (new activation note and lead command)
scripts/ledger.py, round4_migration_check.py (new), round3_migration_check.py, final_reconcile.py,
        handoff_check.py, feature_evidence.py, research_review_check.py, speckit_feature.py
tests/scripts/test_ledger_extend.py (new), test_round4_migration.py (new), test_round3_migration.py,
        test_ledger.py, test_research_review_check.py, test_final_reconcile_round3.py
tests/CMakeLists.txt                           (3 new tests)
```

## Complexity Tracking

None: the declared-scope rule is the minimum change that keeps the validator strict in both ledger states.
