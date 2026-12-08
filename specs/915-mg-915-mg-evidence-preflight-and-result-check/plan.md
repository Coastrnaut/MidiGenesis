# Implementation Plan: `mg_evidence preflight` and `mg_evidence result check`

**Branch**: `feat/mg-913-916-corpus-runner-build` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/915-mg-915-mg-evidence-preflight-and-result-check/spec.md`

## Summary

Port the runner checks of run_experiment.py into tools/evidence: a preflight library (runner_checks.h/.cpp: the steps
entry_hash, multiplicity_registry, analysis_module, claim_table_rules, evidence_build, fixture_manifest, clean_tree,
method_gate and the cluster-count gate), result validation and the wording guard (result_check.h/.cpp), and the
deviation report (deviations.h/.cpp). Commands `preflight`, `result check`, `result wording`, `deviations` and
`deviation-summary` register with one line each in commands.cpp. The E15 endpoint poller is a separate executable
`mg_evidence_poll` (tools/evidence/poll/) that reuses the IP Helper table reader of tools/repo_check's offline probe;
on POSIX it reports not_supported. Tests: `evidence.r7_preflight`, `evidence.r7_result_check` (cmake -P on planted
repositories, run folders and texts; expectations pinned once from run_experiment.py/evidence.py, with a live parity
pass when Python is present) and `evidence.r7_endpoint_poller` (poller self-test).

## Technical Context

**Language/Version**: C++20; Python 3.12 only as the oracle (run_experiment.py and evidence.py stay until MG-951/MG-964)
**Primary Dependencies**: mg_evidence_lib (envelope, canonjson, experiments.h, proc.h runProgram/runGit), the MG-914
freeze port (entries, registry problems, rules sha256, result p problems), mg_core (JSON, sha256, regex)
**Storage**: read-only: frozen.json, multiplicity_registry.json, the experiments file, claim-table rules,
validated_methods.json, evidence-build.json, tests/fixtures/r6/manifest.json, run folders; `deviations --write` merges
one section into the run's deviations.md
**Testing**: evidence.r7_preflight, evidence.r7_result_check, evidence.r7_endpoint_poller (tests/evidence/runner/)
**Target Platform**: Windows x64 (poller reads IP Helper tables); POSIX builds compile, poller reports not_supported
**Project Type**: repository tooling commands plus one helper executable
**Performance Goals**: preflight without binaries under one second; poller sampling at the frozen 100 ms interval
**Constraints**: mg_evidence links mg_core only (no Qt, no network library); process starts limited to git queries
and `--version --json` of the evidence CLIs; the poller opens no connection, only reads tables
**Scale/Scope**: one entry per preflight; result files of a few KB; run folders of up to thousands of attempts

## Constitution Check

| principle | status |
|---|---|
| I Native toolchain | pass: C++/CMake; Python only as the oracle |
| II Offline, deterministic | pass: no network connection; no clock or draw in check output (poller timestamps are its observation) |
| III-IV | n/a |
| V Test-first, evidence | pass: three named CTests with the O3 and O5 planted cases |
| VI Honest claims | pass: not_supported / poller_unavailable never reported as zero endpoints |
| VII Provenance | pass: planted inputs only; registered mode never run on registered inputs |

Post-design re-check: unchanged (pass).

## Project Structure

```text
specs/915-mg-915-mg-evidence-preflight-and-result-check/  plan.md research.md data-model.md quickstart.md contracts/runner-cli.md tasks.md equivalence.md
tools/evidence/runner_checks.h, runner_checks.cpp      # preflight steps, evidence-build check, method and cluster gates
tools/evidence/result_check.h, result_check.cpp        # validate(), wording guard, wording lint
tools/evidence/deviations.h, deviations.cpp            # deviation findings, report, section merge, summary
tools/evidence/runner_commands.cpp                     # preflight, result check|wording, deviations, deviation-summary
tools/evidence/poll/poll_main.cpp, poll_windows.cpp, poll_posix.cpp   # mg_evidence_poll
tools/evidence/commands.h, commands.cpp, CMakeLists.txt  # one line per command; source lines; the poll target
docs/cli/schema/evidence-preflight.schema.json, evidence-result-check.schema.json, evidence-deviations.schema.json, evidence-poll.schema.json
tests/evidence/runner/  runner.cmake, plant/          # evidence.r7_preflight, evidence.r7_result_check
tests/evidence/CMakeLists.txt                          # registrations (appended block)
```

**Structure Decision**: G6's own files (runner_*, result_check*, deviations*, poll/) so G2's pack files do not collide.
The poller is its own target because the mg_evidence link guard refuses network libraries (iphlpapi/ws2_32).

## Complexity Tracking

| item | why needed | simpler alternative rejected because |
|---|---|---|
| separate mg_evidence_poll executable | the endpoint tables need iphlpapi | linking it into mg_evidence breaks the Qt/network-free guard |
