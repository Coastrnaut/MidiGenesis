# Implementation Plan: MG-2400 Within-voice interval and disabled strategies (extends MG-253)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2400-mg-2400-extends-mg-253-multi-seed-semantic-diversity/spec.md`

## Summary

Add a within-voice variant of the MG-253 semantic descriptor (opt-in, enforcement unchanged), a reason-carrying
disable route on the generator registry, the reason in the diversity report, and two planted self-test cases.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `generators` | **Storage**: N/A

**Testing**: CTest; `catalog_tool` sub-command `r8-127-check acNN` (ac01, ac02); `catalog.semantic_diversity` must stay green

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core library

**Performance Goals**: variant cost within 2x of the MG-253 descriptor on the same notes (voice assignment is linear in notes x open voices)

**Constraints**: committed `tests/resources/generated/catalog/semantic-diversity.md` byte-identical; existing `setEnabled` callers unchanged; Qt-free

**Scale/Scope**: about 1.5 h

## Constitution Check

II PASS (deterministic voice rule); V PASS (two planted cases); VI PASS (structural measure, no quality claim). Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/generators/semantic_diversity.h` | add `enum class IntervalReference { EventStream, WithinVoice }` and an overload `semanticDescriptor(notes, ctx, IntervalReference)`; the two-argument form stays the MG-253 descriptor |
| `src/generators/semantic_diversity.cpp` | factor the token loop (line 24 on) so only the `iv` reference differs; voice assignment per Clarifications |
| `include/midigenesis/generators/math.h` | `GeneratorRegistry`: add `Status disable(const std::string& id, std::string reason)` and `std::string disabledReason(const std::string& id) const`; `Entry` gets `std::string disabledReason` |
| `src/generators/engines/math_engines.cpp` | implement `disable` (`registry.unknown`, `registry.bad_reason`); `setEnabled(id, true)` clears the reason (line 75) |
| `tests/tools/catalog_tool.cpp` | report line (line 693) prints "(disabled: REASON)" or "(disabled: no reason recorded)"; new `r8-127-check ac01|ac02` sub-command with planted fixtures (planted faults are patches outside the repository) |
| `tests/catalog/CMakeLists.txt` | register `backlog.r8_127.ac01` and `ac02` (`mg_core_tests catalog_tool r8-127-check acNN`, PASS_REGULAR_EXPRESSION "r8-127 acNN: OK") |

## Design

- Voice assignment: iterate notes sorted (start asc, pitch desc); open voices hold (last pitch, last onset); join the nearest voice with |dp| <= 7 and last onset < this onset, ties to the earliest voice; else open a new voice. `iv` of an onset event = top note's pitch minus the previous pitch of the top note's voice (0 when first), clamped to +-12.
- ac01: interleaved two-line fixture (high C5-D5-E5-F5 and low C3-D3-E3-F3 on alternate eighths): within-voice |iv| <= 2 everywhere; MG-253 descriptor equals a stored copy computed by the two-argument call; single line gives equal tokens in both modes.
- ac02: registry copy with one strategy disabled through `disable(id, "replaced by X")` and a seed-policy defect planted on it; `analyzeDiversity` result lists it in `disabled` with the reason, no violation names it, run count excludes it; `disable(id, "")` refused with `registry.bad_reason`; `setEnabled(id, false)` entry reported "no reason recorded".

## Planted faults

- ac01: variant forced to `EventStream` -> leaps appear -> fails. ac02: disabled strategy run and enforced (skip the `enabled` test) -> violation names it -> fails.

## Follow-up (proposed, not split now)

- Adopt `WithinVoice` for enforcement after a review of changed seed-policy verdicts (lead or owner decision; regenerates the committed report).

## Complexity Tracking

None.
