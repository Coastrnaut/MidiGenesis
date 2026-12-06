# Implementation Plan: Crash-resumable pipeline journal

**Branch**: `feat/mg-873-790-ledger-b-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/789-mg-789-crash-resumable-pipeline-journal/spec.md`

## Summary

`run-all` gains a stage journal (`journal.jsonl`), atomic writes for its own files and `--resume <run-dir>`. Resume
verifies every completed stage (record checksum, inputs hash, output hashes), reuses the verified prefix, removes
partial outputs and left-over temporary files, re-runs the rest and records its decisions in resume.json. Two hidden
test options (`--test-no-verify`, `--test-pause-at N --test-pause-file F`) let the tests show verification matters and
kill at known points. Pre-built before MG-769.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only)
**Primary Dependencies**: scripts/experiments/evidence.py (MG-786 run-all, MG-791 bundle, MG-790 self-check stage)
**Storage**: run folder under out/r6-pipeline/ (gitignored): journal.jsonl, resume.json added
**Testing**: CTest, four Python governance tests in tests/r6/pipeline/resume/ on planted roots (pipeline_plant.py)
**Target Platform**: native Windows x64 (`taskkill /F /T` for the kill-point test)
**Project Type**: research tooling in a desktop application repository
**Performance Goals**: kill-point test under 1800 s (60 killed runs plus resumes of a three-entry registry)
**Constraints**: offline, 0 USD, R6-061 exit classes only, no new exit code, content root of a resumed run equals the
uninterrupted one
**Scale/Scope**: about 200 lines in evidence.py, four tests

## Constitution Check

- I Native Windows toolchain: Python experiment-pipeline exception; `taskkill` only in a test. PASS
- II Local-first, offline, deterministic: no socket; stage order fixed by the plan. PASS
- III Safe optional integrations: no provider, no resend (offline entries only). PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: each named test written and seen failing first. PASS
- VI Honest quality: damaged journals are reported (`stale_journal`), never repaired silently. PASS
- VII Provenance: per-stage input and output hashes; no credentials. PASS
- Round 6: no new exit code; verdict in `outcome`. PASS

## Design (contracts/journal.md)

- Journal writer: append `json.dumps(record, sort_keys=True, separators=(",", ":"))` plus LF, flush, fsync; the
  checksum is sha256 of the same serialization without `checksum`.
- Stage inputs hash: sha256 of the canonical JSON `{stage, registry_sha256, plan_sha256, upstream}` where `upstream` is
  the list of output hashes of the stages it reads, in order: the plan and the entry's dependencies for an entry stage,
  every earlier stage for `summary` and `bundle` (the `plan` stage uses the registry, experiments and fixture manifest
  hashes instead of plan_sha256). The prefix rule below still re-runs every later stage after the first re-run one.
- Fresh run: for each stage, `start` record, run the stage, `done` record with outputs and status.
- Resume: read and verify records; the reused prefix ends at the first stage without a verified `done` record, with a
  different inputs hash or with a mismatching output; a stage whose entry folder holds files not listed in its `done`
  record also ends the prefix. Before re-running: remove `*.tmp` files and the partial entry folders of the re-run
  stages; append to the same journal (sequence continues).
- Kill points: `_point(label)` is called before each journal append (`start:<stage>`, `done:<stage>`), inside the atomic
  write after the temporary file is complete and before the rename (`atomic:<file>`) and in the bundle after the content
  entries are written (`bundle:mid`). With `--test-pause-file` every point is appended to that file; at the N-th point
  the line `PAUSED <n> <label>` is written and the process sleeps until killed.

## Files

- scripts/experiments/evidence.py (journal, atomic writes, resume, test options), scripts/experiments/README.md
- tests/r6/pipeline/resume/: test_journal_atomic.py, test_journal_resume.py, test_journal_torn_record.py,
  test_journal_kill_points.py, resume_common.py (shared kill/resume helpers)
- tests/r6/experiments.cmake (registration; kill points TIMEOUT 1800, RUN_SERIAL)

## Assumptions

- Reversible lead decision: journal in evidence.py, `run-all --resume` instead of a run_all.py script (owner few-files
  rule; scripts/r6 renamed to scripts/experiments).
- Reversible lead decision: downstream = every later stage (conservative).
- Reversible lead decision: the test-only options are hidden argparse options (`help=SUPPRESS`) with a `--test-` prefix,
  inert unless given.

## Known issues

- Pass needs the frozen-build run after MG-769 (divergence note in spec.md).
