# Implementation Plan: Lab arm declared-key check

**Branch**: `feat/mg-887-893-amend1206b` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/spec.md; MG-889 entry of
docs/lab/engineering/autocreator.md (amendment followups1206b).

## Summary

`studio lab arm` (MG-720, src/cli/studio_lab.cpp over mg::labcmd::runArm in src/evolution/lab_commands.cpp) gains an
opt-in boolean `--key-report`. With it, runArm adds `key_report` to the arm JSON: the constraint set's declared key, the
realised composition's stored key, the MG-736 key module's notes-only estimate (estimateKeyWith, KeyMode::NotesOnly,
default profile and input, canonical toJson), a 12-bin duration-weighted pitch-class histogram of the pitched tracks,
and `mode_agrees`/`tonic_agrees`. Without the option nothing changes. A new CTest runs P001 seed 2026 for A0, A1, A2
twice; the trace of the three reports goes to trace.md with a proposed follow-up.

## Technical Context

**Language/Version**: C++20 (MSVC), mg_core (Qt-free) and the studio CLI hosts; CMake script test.
**Primary Dependencies**: mg::labcmd (MG-720), mg::analysis key module (MG-736), ai::ConstraintSet.
**Storage**: none (stdout JSON).
**Testing**: new `cli.r6_lab_arm_key_report` (cmake -P on midigenesis_ws); unchanged `cli.r6_studio_lab_commands`.
**Target Platform**: Windows x64.
**Project Type**: CLI over the Qt-free core.
**Performance Goals**: one extra key estimate per arm run (milliseconds).
**Constraints**: default output byte-identical (no member added without the option); Qt-free core; deterministic.
**Scale/Scope**: ArmRequest flag, runArm block, CLI param and catalog row, generated CLI docs, one test, trace.md.

## Constitution Check

- Qt-free core: the report is computed in mg_core (evolution links analysis already). PASS
- Offline, no provider: A0-A2 are offline engines. PASS
- No fabricated evidence: the trace records the measured numbers only. PASS
- Historical outputs preserved: default arm JSON and SMF unchanged (FR-004). PASS

## Design

1. include/midigenesis/evolution/lab_commands.h: `ArmRequest::keyReport` (bool, default false).
2. src/evolution/lab_commands.cpp runArm: when keyReport, `j["key_report"] = keyReportJson(cs, comp)`:
   `declared` = describeKey(cs.key) or null; `stored` = describeKey(comp.key) when `comp.keyDeclared`, else null;
   `notes_only` = toJson(estimateKeyWith(comp, {NotesOnly})); `pc_histogram` = 12 shares (note duration in ticks per
   pitch class over all non-drum, non-percussion tracks, divided by the total, rounded to 6 decimals; all 0 when there
   are no pitched notes); `mode_agrees`/`tonic_agrees` from the declared key and the estimate's key (null when either is
   missing). Minor detection: the estimate's scale is "major"/"minor"; the declared scale name is compared as is.
3. src/cli/studio_lab.cpp: param `key_report` (boolean) in the `lab arm` catalog row; cmdArm sets q.keyReport; the
   output schema lists `key_report`; `--replay` ignores it.
4. Generated docs: regenerate the CLI catalog, cli.md and parity report the governance checks compare (the generators
   used after earlier catalog changes).
5. tests/cli/studio/lab/r6_lab_arm_key_report.cmake + registration in tests/cli/CMakeLists.txt next to
   cli.r6_studio_lab_commands: P001 text, `--prompt-id P001 --genre-hint ambient --tempo-hint 66 --seed 2026`, arms A0,
   A1, A2 with `--key-report` twice (identical), declared "D minor", estimate defined, histogram 12 shares summing to 1
   +/- 1e-5; the same arm without the option equals the option run minus `key_report` (same smf_sha256, no member).
6. trace.md: the three reports and the verdict on cause (a)/(b) with a proposed follow-up id.

## Project Structure

include/midigenesis/evolution/lab_commands.h, src/evolution/lab_commands.cpp, src/cli/studio_lab.cpp,
tests/cli/studio/lab/r6_lab_arm_key_report.cmake (new), tests/cli/CMakeLists.txt, generated CLI docs,
specs/889-.../trace.md.

## Complexity Tracking

None.
