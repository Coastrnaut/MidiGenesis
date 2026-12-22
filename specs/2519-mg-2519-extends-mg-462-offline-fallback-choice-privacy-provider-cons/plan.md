# Implementation Plan: MG-2519 Offline finish after a budget stop or a stopped run

**Branch**: `feat/r7-g008-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free stop decision gives the song source, reason, announcement and offer from the run's stop, brief state, accepted plan,
campaign export and the person's finish-offline choice; the production command of the real_validation tool uses it for its
song block (today's budget and brief wording unchanged) and gains `--finish-offline yes`, which stops the campaign before any
send and then finishes the song offline from the accepted plan. A Qt-free variation comparison of a remote and an offline song
lists per-track note counts, shared and differing notes with fixed no-equivalence wording.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (orchestration, core score), the real_validation developer
tool (Qt) for the wiring | **Storage**: the run's out folder (existing summary.json and song files) | **Testing**: CTest
`backlog.r8_246.ac01/ac02/ac03` (Qt-free, mg_core_tests) and `backlog.r8_246.ac02_run` (Qt, mg_studio_tests, mock providers)
| **Target Platform**: Windows x64 (Linux/macOS CI) | **Project Type**: library + developer tool
**Constraints**: zero provider calls in the choice run; existing summary fields and wording unchanged; keys planted at run time
**Scale/Scope**: 1 header, 1 source, 2 tests, one block of real_validation.cpp

## Constitution Check

- Qt-free core: decision and comparison in src/orchestration (mg_core). PASS
- Offline default and no silent fallback: every offline finish carries an announcement; the stopped-run finish happens only by
  the person's explicit choice (MG-462 rule). PASS
- No automatic resend: with the choice, the campaign stops at the first before-send point, so nothing is sent or resent. PASS
- Mocks never count as real models: the run test uses the tool's mock adapters, labelled mock. PASS
- No credentials: the run test writes a fake key built at run time into its temporary folder. PASS
- Historical outputs: budget and brief announcements are byte-identical; only the interrupted case gains the `offer` key. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/stop_finish.h       StopFinishInput, StopFinish, decideStopFinish(), compareFinishVariants()
src/orchestration/stop_finish.cpp
tests/tools/real_validation.cpp                       production: song block uses decideStopFinish; --finish-offline yes
tests/core_standalone/mg2519_stop_finish_check.cpp    modes budget, stopped, compare
tests/qt/mg2519_finish_offline_run_test.cpp           mock production run: stop after the plan, then --finish-offline yes
tests/privacy_provider_r7.cmake                       registrations
tests/governance/gate_core_step/core-step-dropped-tests.tsv   rows for the three Qt-free tests
```

## Complexity Tracking

None.
