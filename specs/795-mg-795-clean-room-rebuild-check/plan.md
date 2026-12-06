# Implementation Plan: Clean-room rebuild check

**Branch**: `feat/mg-795-820-provenance` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/795-mg-795-clean-room-rebuild-check/spec.md`

## Summary

A new command of the MG-786 orchestrator, `python -I scripts/experiments/evidence.py cleanroom`, with two modes:
compare two existing bundles (`--reference A --candidate B`), or make the candidate in a clean room (`--reference A
--commit SHA`): a detached `git worktree add` under `out/cleanroom/`, configure and Release build with the committed
presets (skipped with `--dev-bin`), `evidence.py run-all` from the worktree's own scripts into a fresh run folder, the
MG-791 bundle, the comparison, then `git worktree remove --force` and `git worktree prune`. Output:
`cleanroom-report.json` and `.md`. Pre-built before MG-769: tests on synthetic bundles and planted git roots with the
slot's Release binaries only.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only: json, zipfile, subprocess, shutil)
**Primary Dependencies**: scripts/experiments/evidence.py (MG-786 run-all, MG-789 journal, MG-791 bundle and verify)
**Storage**: out/cleanroom/<run-id>/ (worktree, removed afterwards) and out/cleanroom/<run-id>-report/ (kept;
gitignored)
**Testing**: CTest, two Python governance tests in tests/r6/pipeline/cleanroom/ (synthetic bundles built from
tests/r6/pipeline/bundle/fixture-run; planted git roots from tests/r6/pipeline/orchestrator/pipeline_plant.py)
**Target Platform**: native Windows x64
**Project Type**: research tooling in a desktop application repository
**Performance Goals**: each named test under 600 s (the lifecycle test runs a one-entry planted pipeline twice)
**Constraints**: offline, 0 USD, R6-061 exit classes only (0, 2, 3, 5), never reads out/r6-holdout, no home-directory
path in any committed fixture, mg_core untouched, no Debug build
**Scale/Scope**: one script extended (about 200 lines), two tests, one golden file

## Constitution Check

- I Native Windows toolchain: Python is the owner's experiment-pipeline exception (scripts/experiments/); the build step
  uses the committed CMake presets only. PASS
- II Local-first, offline, deterministic: no socket; the comparison is a pure function of two zips. PASS
- III Safe optional integrations: not touched. PASS
- IV MIDI correctness: MIDI files compared byte for byte. PASS
- V Test-first: both named tests written and seen failing before the command exists. PASS
- VI Honest quality: a content difference can never be reported as identity; failed steps are named. PASS
- VII Provenance: report records commit, roots, steps and the main checkout state; no credentials. PASS
- Round 6: no new exit code; verdicts in `outcome`; never commits, branches or tags. PASS

## Design

See [contracts/cleanroom.md](contracts/cleanroom.md) for the command, the report schema and the verdicts, and
[data-model.md](data-model.md) for the report fields.

1. Arguments: `--reference` is required; exactly one of `--candidate` and `--commit`; `--dev-bin` only with
   `--commit`; `--report-dir` optional. Violations exit 2.
2. Compare (pure): `verify` both zips (MG-791); a non-zip or missing file exits 3 and a zip without a manifest exits 5
   (the verify classes); a `bundle_mismatch` gives the verdict `invalid_bundle`. Then read both zips: for every
   `content/` path in either, `missing in candidate`, `missing in reference` or, when the bytes differ, the first
   differing offset (the length of the common prefix). For every `environment/` path that differs, the JSON field
   diff (dotted paths of differing leaves; lists indexed `[i]`) for `.json` and `.jsonl` (line index), else `bytes`.
   Verdict `identical` only when the content roots are equal and there is no content difference.
3. Clean room: run id `cleanroom-<UTC yyyymmddThhmmssZ>-<short sha>`; record the main checkout state (HEAD, `git
   branch --list`, `git worktree list --porcelain`, `git status --porcelain`); `git worktree add --detach
   out/cleanroom/<id>/src <sha>`; without `--dev-bin`: `cmake --preset <configure>` and `cmd /c start /belownormal /wait
   /b cmake --build --preset <build> -j 8 --target <clis>` inside the worktree, then copy the Release output folder to
   `out/cleanroom/<id>/bin/release` and pass `--bin-root`; with `--dev-bin`: pass it on. Run `python -I
   <worktree>/scripts/experiments/evidence.py run-all --root <worktree> --out <id>/run` (the run folder is outside the
   source tree so the tree stays clean; run-all bundles it as its last step). Compare with the reference. Finally
   `git worktree remove --force` and `git worktree prune` (also after a failed step, in `finally`), record the state
   again and set `main_checkout_unchanged`.
4. Presets: the build preset comes from the evidence build record (`configurations.release.preset`) when present,
   else `windows-msvc-release`; its configure preset is read from CMakePresets.json of the worktree; the targets are the
   record's `clis`, else `midigenesis` and `midigenesis_studio_core`.
5. Report: `cleanroom-report.json` (sorted keys, LF) and `cleanroom-report.md` written atomically into the report
   folder (default `out/cleanroom/<id>-report/`, compare mode `out/cleanroom/compare-report/`); the JSON is printed.

## Files

- scripts/experiments/evidence.py (command `cleanroom`), scripts/experiments/README.md (one line)
- tests/r6/pipeline/cleanroom/: test_cleanroom_compare.py, test_cleanroom_planted_diff.py, cleanroom_common.py,
  compare-golden.json
- tests/r6/experiments.cmake (registration), tests/fixtures/pins-manifest.json (pins regenerated),
  tests/r6/end_user_paths/honesty-reasons.json (the two PASS_REGULAR_EXPRESSION tests)
- Evidence: `.autonomy/evidence/MG-795/` (test command, exit code, log sha256, revision) and
  tests/r6/pipeline/cleanroom/compare-golden.json

## Assumptions

- Reversible lead decision: a command of evidence.py instead of a new script (owner 2026-12-05 few-files rule).
- Reversible lead decision: a compare-only mode (`--candidate`) exposes the comparator for tests and for comparing two
  existing bundles; `--dev-bin` runs the lifecycle without a build (development, never of record).
- Reversible lead decision: the pipeline run folder sits beside the worktree (out/cleanroom/<id>/run), not inside it,
  so the clean-room source tree stays exactly the commit.
- Reversible lead decision: the first differing offset is reported in the canonical content bytes (the bytes the
  content root hashes), not in the raw run-folder file.
- The real build step is exercised only by E26 (MG-825) on the evidence commit; it needs the developer environment
  (`cmake -P cmake/msvc_env.cmake -- ...`).

## Known issues

- Pass needs the frozen-build run after MG-769 (divergence note in spec.md).
- The build step without `--dev-bin` is not exercised by the named tests (it builds a full tree); E26 runs it.
- /speckit-analyze 2026-12-06: 0 CRITICAL, 0 HIGH. LOW: the edge case "leftover clean-room folders are never reused"
  is met by the timestamped run id (T009) and has no separate test; LOW: US3 has no named test by design (E26).
