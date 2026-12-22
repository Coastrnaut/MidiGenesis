# Implementation Plan: MG-2372 Extends MG-208 Bass specialist

**Branch**: `feat/r7-g132-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two opt-in additions to the MG-208 bass specialist: named deliberate rubs (locked bass notes near a kick) reported as
information, kept by every proposal and excluded from flam counts; and a syncopated-kick switch that measures off-beat
kicks met by the bass and adds a weighted term to candidate ranking. Both default off, so MG-208 output is unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (orchestration, mgl transaction dry run); no Qt
**Storage**: none (staged proposals through the existing MG-202 composition state)
**Testing**: CTest; new core_standalone check program in mg_core_tests, PASS_REGULAR_EXPRESSION
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: library (mg_core)
**Performance Goals**: same as MG-208 (one extra pass over kicks per measure)
**Constraints**: byte-identical MG-208 output with options off; offline; deterministic
**Scale/Scope**: one header, one source, one check program, test registration

## Constitution Check

- Qt-free core: pass (mg_core only).
- Offline default, no provider: pass (no provider path touched; commentary path unchanged).
- Locks and user approval: pass (rubs must be locked; proposals are staged; approval stays the person's).
- Fixture hashes / goldens: pass (no golden changes; options off reproduce MG-208).
- Role tools: unchanged (the bass specialist's tool list is not edited).

## Project Structure

```text
include/midigenesis/orchestration/bass_specialist.h        # appended fields
src/orchestration/specialists/bass_specialist.cpp          # rub validation, measure split, ranking term
tests/core_standalone/bass_rub_syncopation_check.cpp       # new check program (4 modes)
tests/agent_insight.cmake                                  # backlog.r8_099.* registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv # 4 rows
```

**Structure Decision**: extend the MG-208 module in place with appended fields; the existing Qt unit test
tests/unit/test_orch_bass.cpp is the unchanged regression guard.

## Complexity Tracking

None.
