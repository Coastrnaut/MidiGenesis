# Implementation Plan: Pipeline self-check

**Branch**: `feat/mg-873-790-ledger-b-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/790-mg-790-pipeline-self-check/spec.md`

## Summary

A `selfcheck` command of the MG-786 orchestrator (`python -I scripts/experiments/evidence.py selfcheck <run-dir>
[--phase pre|post|all] (--bin-root DIR | --dev-bin DIR)`) and two `run-all` steps (preflight before any entry,
postflight after the last) write selfcheck.json with one line per check and an outcome `pass` or `selfcheck_failed`.
Preflight reuses the R6-002 runner's evidence-build check (`--version --json` fields) and endpoint poller (100 ms
tables plus the 1 s bound sweep). Pre-built before MG-769.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only)
**Primary Dependencies**: scripts/experiments/evidence.py (MG-786), scripts/experiments/run_experiment.py
(`check_evidence_build`, `version_json`, `poll_process`, `qt_path_env`), freeze (entry texts)
**Storage**: run folder (gitignored): selfcheck.json (content), selfcheck-probe.json (environment, MG-791)
**Testing**: CTest, three Python governance tests in tests/r6/pipeline/selfcheck/ on planted roots with a planted
evidence-build record and a bin root of the slot's binaries (pipeline_plant.py)
**Target Platform**: native Windows x64 (endpoint tables through iphlpapi, bound sweep through PowerShell, no admin)
**Project Type**: research tooling in a desktop application repository
**Performance Goals**: each test under 600 s
**Constraints**: offline (the planted outbound attempt connects to the host's own non-loopback address), 0 USD, R6-061
exit classes only, no timing or home path in selfcheck.json
**Scale/Scope**: about 200 lines in evidence.py, three tests, planted-report.json

## Constitution Check

- I Native Windows toolchain: Python experiment-pipeline exception. PASS
- II Local-first, offline: the probe measures offline behaviour; the planted connection never leaves the host. PASS
- III Safe optional integrations: no provider. PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: planted defects first. PASS
- VI Honest quality: a check that cannot run fails (never a silent pass). PASS
- VII Provenance: observed hashes and version fields recorded; binary sha256 informational. PASS
- Round 6: verdict in `outcome`, no new exit code. PASS

## Design (contracts/selfcheck.md)

Preflight:
- `entry_hashes`: `check()` of MG-786 (registry against preregistered texts); fail names the stale entries.
- `fixture_manifest`: manifest present and parsed; its `set_sha256` equals the evidence-build record's
  `fixture_set_sha256` (bin-root mode); and its sha256 (LF) equals the value an earlier selfcheck.json of this run
  folder recorded, when there is one; observed: the sha256 and the set sha256.
- `evidence_build`: bin-root mode: `check_evidence_build(record, bin_root, ["release"])`; dev mode: every studio CLI in
  the folder answers `--version --json` with all R6-003 fields (and, when the run folder has an earlier selfcheck.json,
  the same values); observed: the fields per CLI.
- `outbound_probe`: `poll_process([studio_core, "--version", "--json"])`; endpoints classified: remote address set and
  not loopback, or local address of a `listen`/`bound` endpoint not loopback -> fail; a poller error -> fail.
  Test-only hidden option `--test-probe-cmd JSON` replaces the command.

Postflight (needs summary.json; absent -> `results_complete` fails):
- `results_complete`: each summary entry: `ran`/`failed` -> `E-NN/result.json` with outcome and, unless not_run or
  not_estimable (reason required), `primary.interval` member and `primary.mde`; other statuses -> a reason.
- `attempt_logs`: each `E-NN/attempts.jsonl` parses, seq 1..n, exclusion records == result `exclusions`.
- `deviations_listed`: each `E-NN/deviations.md` present; resume.json's torn record (if any) listed in its deviations.
- `outputs_declared`: walk the run folder; allowed top-level files (spec clarification) and E-NN folders of entries
  with status ran or failed.

run-all: preflight right after the plan stage starts the run; on failure the summary (outcome `selfcheck_failed`, every
entry `not_run` with reason `preflight failed`) is written and no entry runs; postflight in the summary stage before
the summary is written; selfcheck.json written in the summary stage.

## Files

- scripts/experiments/evidence.py (command `selfcheck`, run-all steps), scripts/experiments/README.md
- tests/r6/pipeline/selfcheck/: test_selfcheck_preflight.py, test_selfcheck_postflight.py, test_selfcheck_planted.py,
  planted-report.json (written by the planted test, committed as evidence of the development run)
- tests/r6/experiments.cmake (registration)

## Assumptions

- Reversible lead decision: command of evidence.py (owner few-files rule).
- Reversible lead decision: offline_probe.py is gone; the secondary check is the poller's bound sweep plus loopback-only
  binding on every endpoint (E15's owner-accepted method).
- Reversible lead decision: the swapped binary is planted as another program (the Python interpreter copied over the
  studio CLI), since only one build exists before MG-769.

## Known issues

- Pass needs the frozen-build run after MG-769 (divergence note in spec.md).
