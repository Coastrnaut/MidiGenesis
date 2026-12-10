# Implementation Plan: CI signal, concurrency and cancel policy (MG-1011)

**Branch**: `round8/mg-1011-1014-buildci` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1011-mg-1011-ci-signal-concurrency-cancel-policy/spec.md`

## Summary

Edit the three workflow files and add one script-mode check:

- **Concurrency** (FR-001, FR-002), the same in all three workflows:
  `group: <workflow>-${{ github.event_name == 'workflow_dispatch' && github.run_id || github.ref }}` and
  `cancel-in-progress: ${{ github.event_name != 'workflow_dispatch' }}`. Push and pull-request runs keep one group per
  ref and still cancel; each manual run has its own group and is never cancelled.
- **macOS compile shards** (FR-003): job-level `continue-on-error: true`; the "Compile this shard's object files" step
  gets `timeout-minutes: 20` and `continue-on-error: true`; the cache save keeps `if: always()`.
- **Slowest tests** (FR-005): windows-ci test-summary already writes them; linux-ci test-summary gets the same list;
  macos-ci core and qt jobs get an information-only step that reads ctest's `CTestCostData.txt` of that job and writes
  the 15 slowest tests to `$GITHUB_STEP_SUMMARY`.
- **Queue facts** (FR-006): one information-only step in windows-ci and linux-ci test-summary and in macos-ci qt job
  (last job), with job-level `permissions: actions: read` (`contents: read` kept), that lists the current run's jobs
  through `gh api repos/${{ github.repository }}/actions/runs/${{ github.run_id }}/jobs` and writes, per job, queue
  wait (started_at - created_at) and run time (completed_at - started_at; "running" for the job itself).
- **Linux runtime** (FR-007): information-only step after the identity step in linux-ci build-release: prints
  `ldd --version` first line, the math runtime name (`mg_core_tests r7_stats_check math_runtime`) and whether
  `tests/fixtures/runtime-pins/glibc-<version>` exists.
- **Check** (FR-008, FR-009): `tests/cmake/ci_signal_policy_test.cmake`, CTest `build.ci_signal_policy` in
  tests/build.cmake. A line-based reader splits each workflow into top-level keys, jobs and steps and applies the rules
  of contracts/ci-policy-check.md; then it writes 5 planted copies into its WORK folder, re-runs the rules on each and
  requires each to be refused with the expected rule id.

## Technical Context

**Language/Version**: CMake 3.25+ script mode; GitHub Actions YAML; PowerShell (windows-ci steps) and bash (linux,
macOS steps) inside workflow steps only

**Primary Dependencies**: none new; `gh` is preinstalled on GitHub-hosted runners (used only in information steps)

**Storage**: files only (scratch folder in the build tree for planted copies)

**Testing**: CTest `build.ci_signal_policy` with 5 planted negatives; real CI runs only after the paid window (lead)

**Target Platform**: check runs on every host (no compiler); workflows run on GitHub-hosted runners

**Project Type**: CI configuration and a build-description check

**Performance Goals**: the check finishes in under 10 s (not sampled; a ctest TIMEOUT of 120 s bounds it)

**Constraints**: no product, preset or compiler-flag change (Windows outputs unchanged); test jobs blocking; no
timeout change on test jobs; no retry options; nothing pushed to main, no CI triggered during the paid window

**Scale/Scope**: 3 workflow files, 1 new script, 1 registration block

## Constitution Check

- I Native toolchains: no toolchain or flag change; Windows outputs byte-identical (only YAML and a test script). PASS
- II Offline core: untouched; the `gh api` call runs only on GitHub runners inside CI, never in the build or tests. PASS
- V Test-first: the check and its planted negatives are written before the YAML edits and fail on the old YAML
  (rules R1 and R3 fail on the current files). PASS
- VI Honest quality: test jobs stay blocking; information steps say "(information only)"; no fabricated timing. PASS
- VII Privacy: no secrets; job-level least privilege (`actions: read` only where queue facts are read). PASS
- Tooling rule (C++/CMake, no Python tooling): the check is a CMake script. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1011-mg-1011-ci-signal-concurrency-cancel-policy/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ci-policy-check.md
├── checklists/requirements.md, checklists/ci.md
└── tasks.md, analyze.md
```

### Source Code (repository root)

```text
.github/workflows/windows-ci.yml   concurrency, queue-facts step, actions:read on test-summary
.github/workflows/linux-ci.yml     concurrency, slowest tests + queue facts in test-summary, Linux runtime step
.github/workflows/macos-ci.yml     concurrency, non-blocking compile shard, step limit, slowest tests, queue facts
tests/cmake/ci_signal_policy_test.cmake   new check (rules + planted cases)
tests/build.cmake                  registration of build.ci_signal_policy
```

**Structure Decision**: the check sits beside the other build-description checks (tests/cmake/*_test.cmake,
registered in tests/build.cmake), outside the shared tests/governance/r8 folder (S1) and outside tests/CMakeLists.txt
(S7).

## Complexity Tracking

None.
