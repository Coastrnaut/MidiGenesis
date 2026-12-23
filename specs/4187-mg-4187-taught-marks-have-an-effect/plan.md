# Implementation Plan: Taught chart marks have an effect or a remark

**Branch**: `feat/mg-4187-4188-chart-marks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4187-mg-4187-taught-marks-have-an-effect/spec.md`

## Summary

Research R30 found seven MG Chart marks and options that the song sheet teaches but that change nothing in the MIDI, while the
chart check accepts the chart with no finding. This feature adds one remark per case to the check. No note, controller or MIDI
byte changes. The two remarks about placement (a KIT `over` that also clears the hand drums, a LAYER left out of a section) are
notes, made where the notes are placed (the expander). The five remarks about marks that do nothing are notes too, made from the
read chart (the reader diagnostics); none counts as an unplayed authored control, and no count, exit code or `--strict-warnings`
result of an existing chart changes (lead's decision 1 of 23 December). The rules versions are one table of twelve built on
MG-4253 (round2/factory-2 35f57f9111): checks name `/10` to `/15`, and `factory reprove` re-proves each record by its own
version and refuses an unknown one by name (decision 2). The LAYER note names its line and the use that leaves it out (decision 3,
MG-4268's LAYER case).

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets), CMake 3.25

**Primary Dependencies**: none new; `mg_core` (src/mgl) stays Qt-free and network-free

**Storage**: N/A (no stored record changes; remarks appear only in checks run after the change)

**Testing**: CTest; a core check program (tests/mgl) for the remarks, the MIDI byte guard and the taught-mark comparison; a CLI
script test (tests/cli) on the user's way (`midigenesis_ws studio chart check --dialect funk --json`, `midigenesis chart lint`,
`midigenesis midi-export`)

**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged

**Project Type**: library (mg_core) with CLI front ends

**Performance Goals**: the check stays linear in the chart; the KIT-over count reuses the expander's existing removal pass

**Constraints**: no change of any compiled note or of a metric value (MG-4183's rule, applied here too); the MIDI bytes of every
test chart stay as on the base revision; MGL schema and grammar, `theory::instrumentForTrack`, frozen hashes, song sheet wording
and metric registry rows are not touched

**Scale/Scope**: 7 notes (one of them `chart.velocity.late_at`, the late-`@` case), a table of 12 rules versions, about
20 small made-up charts in the tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | How this plan meets it | Result |
|---|---|---|
| I. Native toolchains | C++ and CMake only; no new script language; the CLI test is a `cmake -P` script | pass |
| II. Local-first, deterministic core | remarks are computed from the chart text alone; the core stays Qt-free; same input, same findings | pass |
| III. Modular engines | the change stays inside src/mgl (reader diagnostics, expander remark text, code table) | pass |
| IV. Verified MIDI correctness | a byte guard compares each test chart's MIDI with the base revision's; the corpus hash tests stay green | pass |
| V. Proportionate, honest verification | each AC has a test on the user's way with a planted fault; no mock counts as a real model (none used) | pass |
| VI. No unsupported claims | the KIT-over note only names today's behaviour; whether `over` should clear hand drums stays open | pass |
| VII. Provenance and licence | made-up charts only, no real song names; the research run folder is read only | pass |
| Quality gates | rules versions change with the codes (chart_codes.cpp rule); checklists reviewed before analyze | pass |

No violation; Complexity Tracking stays empty.

## Project Structure

### Documentation (this feature)

```text
specs/4187-mg-4187-taught-marks-have-an-effect/
├── plan.md              # this file
├── research.md          # Phase 0: decisions per case
├── data-model.md        # Phase 1: the remark and the taught-mark row
├── quickstart.md        # Phase 1: how to see each remark
├── contracts/
│   └── check-findings.md  # the new codes, severities, messages and rules versions
└── tasks.md             # Phase 2 (/speckit-tasks)
```

### Source Code (repository root)

```text
src/mgl/
├── chart_expand.cpp     # KIT-over note (count of removed own-lane notes), LAYER-skipped note
├── chart_codes.cpp      # kExpand rows for the two notes, placed before the generic "note: " row
├── chart_diagnose.cpp   # the five notes (N marks, len= unused, copy options unused, compound SWING, late @)
include/midigenesis/mgl/
└── chart_check.h        # the rules versions /10 to /15 (MG-4221 adds /16 to /21)

tests/mgl/
├── chart_marks_check.cpp  # new: remarks, MIDI byte guard, taught-mark comparison, planted faults
└── CMakeLists.txt         # registers core.chart_marks_* tests
tests/cli/
├── chart_marks.cmake      # new: the user's way (studio chart check --json, chart lint, midi-export)
└── CMakeLists.txt         # registers cli.chart_marks_* tests
tests/mgl/chart_format3_check.cpp, tests/mgl/chart_chords_check.cpp  # rules-version expectations follow the bump
```

**Structure Decision**: the remarks live where the facts are. Placement facts (what `over` removed, which LAYER was left out) are
known only while notes are placed, so the expander says them through its existing `say()` channel, which the check already turns
into findings. Mark facts (an N line's `!`, a PAT's `len=`, a copy's options, SWING with a metre, an `@` position) are visible in
the read chart, so the reader diagnostics add them, as they already do for `chart.mark.short_ignored`. Neither path touches the
notes the expander writes.

## Public pages

`docs/mgl/chart.md` (the codes, the rules versions, `check-corpus`) and `docs/cli/README.md` (`midi-export` and its count of
unplayed controls) name this behaviour; both change with this feature.

## Complexity Tracking

None.
