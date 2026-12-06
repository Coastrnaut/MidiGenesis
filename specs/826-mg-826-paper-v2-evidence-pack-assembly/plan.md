# Implementation Plan: Paper v2 evidence pack assembly

**Branch**: `feat/mg-807-826-evidence-pack` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/826-mg-826-paper-v2-evidence-pack-assembly/spec.md`

## Summary

A new `release` command family in `scripts/experiments/evidence.py` (lead decision D1 of the round plan: the Paper v2
evidence pack is the round's deliverable):

- `evidence.py release assemble (--bin-root DIR | --dev-bin DIR | --run RUN-DIR) [--reproduce-build DIR]
  [--root DIR] [--out DIR] [--manuscript FILE]` runs, in order and without a human step: the pipeline (`run-all` with
  reuse; it already runs the self-check pre/post, the journal and the bundle), `verify` of the bundle, `claims holm`,
  `claims table`, `tables`, `lineage write` (one record per rendered table), `reproduce` (when a build is given),
  `cli-reference write`, `drift-check` and the citation check (`citations.py`), then writes `release-manifest.json` and
  `README.md` into evidence-release/.
- `evidence.py release check [--root DIR] [--release DIR] [--bundle FILE]` verifies an assembled release: completeness
  against the evidence registry, the bundle hash and roots, the self-check, and every claim status against the frozen
  rules recomputed from family-table.json.

The existing steps are called in-process through their `*_main` functions (their JSON summaries captured), so the
release adds no second implementation of any step. Pre-build: the assembly and the check run on planted pipeline roots
(tests/r6/pipeline/orchestrator/pipeline_plant.py with entries E81 and E82 and the slot binaries); the release of record
waits for MG-769 and every predecessor (Run hold).

## Technical Context

**Language/Version**: Python 3.10+ standard library, run with `python -I`
**Primary Dependencies**: evidence.py steps of MG-786/789/790/791/796/820/821/823/824/754, citations.py (MG-663),
freeze.py and stats.py (Holm through `claims holm` only)
**Storage**: docs/lab/engineering/rounds/round6/evidence-release/ (release-manifest.json, README.md, family-table.json,
claim-table.md/.json, tables/, lineage/, cli.md, drift.json, citations.json); pipeline run folders and the bundle under
out/r6-release/ (gitignored); evidence `.autonomy/evidence/MG-826/release-selfcheck.json` (never committed)
**Testing**: governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse
(`tests/r6/release/test_release.py <case> --midigenesis EXE --studio-core EXE`), registered in
`tests/r6/release/release.cmake`, included from tests/r6/experiments.cmake like cli_reference.cmake
**Target Platform**: Windows x64, offline
**Project Type**: script-only release driver (scripts, tests, docs)
**Performance Goals**: the assembly adds under 2 minutes to the pipeline on the planted root; the check under 30 s
**Constraints**: exit codes 0/2/3/5 only, verdict in `outcome`; docs/lab/paper/ read only; no publish, tag or upload;
0 USD; never reads out/r6-holdout
**Scale/Scope**: every entry of scripts/experiments/evidence_registry.json

## Constitution Check

- Python only in scripts/experiments/ plus its tests, added to the existing evidence.py: PASS.
- Qt-free core untouched; no src/ change; the only CMake change is the feature's own test registration: PASS.
- Offline default, zero outbound connections, no spend: PASS (FR-010).
- No fabricated evidence: the pre-build never writes a release of record; a release without the evidence-build record is
  marked `of_record: false` (FR-011): PASS.
- No publication or tag without owner authorisation: PASS (Clarification Q1).

## Design decisions (lead, reversible)

- **D1 Sources of the run**: `--bin-root` (evidence build, of record when the evidence-build record exists and matches)
  or `--dev-bin` runs `run-all` with reuse into `out/r6-release/<UTC stamp>/pipeline`; `--run RUN-DIR` assembles from an
  existing completed run folder (development and the planted tests; never of record unless that run used `--bin-root`).
- **D2 Reproduce**: runs with `--reproduce-build DIR`, defaulting to `--bin-root` when that is given; otherwise the
  manifest records `reproduce: {"outcome": "not_run", "reason": "no build given"}`. A `differs` or `wrong_build` verdict
  is recorded and does not stop the assembly (the release check reports it).
- **D3 Driving-tree commit**: the reuse rule of MG-786 is kept: a result is reused only when its driving commit is the
  driving tree's commit or an ancestor of it; any other commit re-runs the entry. Changing that rule would be a new MG id
  (cycle-time rule 8).
- **D4 Claim-status check**: `release check` recomputes the claim table from the committed family-table.json with the
  frozen rules (`claim_table`) and compares each reason's after status and the round-level count with claim-table.json;
  a difference is `claim_status_mismatch` naming the reason. It also recomputes the family table from the committed
  results and compares every adjusted p (`holm_mismatch`).
- **D5 Manifest p-values**: raw p from the result file; `adjusted_p` from the reason family of family-table.json;
  `round_adjusted_p` from its round level; both null for entries without a contrast family.
- **D6 Findings, not failures**: drift, citation findings, claim statuses and the E26 outcome are recorded in the
  manifest as findings; the reproduce verdict is recorded too and becomes a `reproduce_differs` defect of the check (D7),
  but never stops the assembly; the assembly exits 0 with outcome `assembled` (or `assembled_with_findings`). A step that cannot run
  (missing manuscript, missing paper folder) is recorded with its exit code as `not_run`, never silently skipped.
- **D7 Defects of the check**: `incomplete` (registered entry missing or listed twice, named), `hash_mismatch` (bundle
  does not verify, or manifest content/environment root or bundle sha256 differs, named), `selfcheck_failed`,
  `claim_status_mismatch`, `holm_mismatch`, `reproduce_differs` (differs or wrong_build; not_run only when the release
  is of record); outcome `verified` with none.

- **D8 Lineage table list and planted families**: the lineage table list is derived from the table specs (one table per
  spec over the entries with a result in the bundle) and numbers.md (a number attributed to its result's `primary` block
  when the field is not top-level). The planted MG-786 root freezes add-only and refuses contrast entries without a
  powered design, so the p = 1 rule is exercised by MG-820's tests; the release test checks that the family and
  round-level adjusted p (including a not_run member at p = 1) are copied into the rows.
- **D9 Bundles outside the root**: the manifest stores the bundle path relative to the root; a run folder outside the
  root (tests only) is named `<external>/bundle.zip` and the check takes `--bundle`.

## Project Structure

```text
scripts/experiments/evidence.py                 # release assemble / release check (added section)
scripts/experiments/README.md                   # one row for the release command
tests/r6/release/test_release.py                # the three named tests (planted pipeline root)
tests/r6/release/release.cmake                  # ctest registration (included from tests/r6/experiments.cmake)
docs/lab/engineering/rounds/round6/evidence-release/README.md   # written by the release of record (held)
docs/lab/engineering/rounds/round6/evidence-release/release-manifest.json   # held
```

## Phases

- Phase 0: research.md (reuse of the existing steps, reuse key, Holm sources, citations).
- Phase 1: data-model.md (manifest, entry row, check report), contracts/release-cli.md, quickstart.md.
- Implementation (pre-build): assemble and check on planted roots; tests; README row.
- Held: the release of record on the evidence build (after MG-769 and every predecessor, E26 last).
