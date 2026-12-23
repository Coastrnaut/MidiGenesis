# Implementation Plan: Stable request and attempt ids across resume (extends MG-1218)

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2775-mg-2775-extends-mg-1218-cli-checkpoint-and-resume/spec.md`

## Summary

The real_validation developer tool names each wire-log request by `target#<send number>@<time>`, which differs in every
process. With a checkpoint, every request already has a stable checkpoint key (`<window>#<n>`, `loop:<window>#<n>`). This
feature writes that key as `request_key`, and the run's `--attempt` as `attempt`, on every wire-log line about a request,
and writes a `replayed` line when a single-turn answer is served from the checkpoint. One new QTest slot proves the ids
are equal across a resume on the fake claude programs.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: `mg_real_validation` (tests/tools/real_validation.cpp), the fake claude programs of MG-1215..1219
**Storage**: JSON-lines files in the test's temporary folder (wire.jsonl, the checkpoint)
**Testing**: QTest slot `stableRequestIdsAcrossResume` of `test_real_validation_cli`, registered as `backlog.r8_502.ac01`
**Target Platform**: Windows x64 (primary), Linux and macOS CI
**Project Type**: developer tool (test-time only) plus its test
**Performance Goals**: the slot runs under 60 s (CTest timeout 900 s like the suite)
**Constraints**: mocks and fakes only; never `claude`, a provider or spend; no `fullsong --dry-run` as a no-send probe;
product CLI (src/cli*) untouched
**Scale/Scope**: about 30 changed lines in one tool file, one test slot, one registration line

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- Qt-free core: mg_core unchanged. PASS.
- No live model calls; no silent resend: the feature only names requests; the resume rules of MG-1218 are unchanged. PASS.
- Mocks never count as real models: every record of these runs stays `mock: true`. PASS.
- Byte-identical goldens: no golden holds wire-log lines of a checkpointed run (checked during implement). PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2775-mg-2775-extends-mg-1218-cli-checkpoint-and-resume/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/wire-request-ids.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/real_validation.cpp       # request_key/attempt on wire lines; `replayed` line
tests/qt/test_real_validation_cli.cpp # new slot stableRequestIdsAcrossResume
tests/qt/CMakeLists.txt               # add_test backlog.r8_502.ac01 (shared file)
```

**Structure Decision**: the new slot reuses the suite's fake programs and `run()` helper, as MG-1218's
`resumeWithoutResending` does.

## Design

- A thread-local `t_requestKey` holds the checkpoint key of the request being sent; `ReplayProvider::send` sets it
  before the inner send and clears it after. A helper `stampRequest(Json&, key)` adds `request_key` and `attempt`
  (`g_attempt`) when the key is not empty; both are documented optional wire fields (header lists, privacy guide).
- `WireGuard` stamps its `dispatch` and `result` lines with `t_requestKey`.
- `ReplayProvider` stamps `uncertain_not_resent` and `replay_refused`, and writes `{"event":"replayed","key":...}` with
  the stamp when it serves a saved answer.
- `runCliLoopCell` stamps its `dispatch`, `result`, `loop_replayed`, `uncertain_not_resent` and `replay_refused` lines
  with `cpKey`.
- Without a checkpoint `t_requestKey` stays empty: no `request_key` is written (spec scenario 4).
- **Test** (`stableRequestIdsAcrossResume`): run 1 (`--attempt 3`, checkpoint, tool_use, fakes); collect
  request_key -> attempt from its `dispatch` lines (each key once). Remove the last `loop_answer` from the checkpoint.
  Run 2 (same command): every key of run 1 appears on a `loop_replayed`, `replayed` or `uncertain_not_resent` line of
  run 2 with attempt 3; at least one of each of `loop_replayed` and `uncertain_not_resent`; run 2 has no `dispatch`
  line for those keys. A run without a checkpoint writes no `request_key`.
- **Planted fault (FR-007)**: during implement, `stampRequest` is temporarily made to write nothing (the MG-1218 state);
  the slot must fail; then reverted.

## Complexity Tracking

None.
