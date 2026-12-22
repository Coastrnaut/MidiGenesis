# Implementation Plan: Critique report, musician: present (continued) (MG-2243)

**Branch**: `feat/g-critique-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2243-mg-2243-critique-report-musician-present-continued-2-of-2-8-row-ceil/spec.md`

## Summary

Three small additions to passed features, two asks proved by existing tests:

1. The MG-472 findings view gains a support statement per finding (`AgentFinding::supportText()`), written into each
   finding's text line after the severity and shown in a new "Support" column right after Severity of the findings panel.
2. `NavigationTarget` gains `wholeSong` (song has at least one bar, no cited notes, bars 1 to the song's last bar or
   beyond); its text reads "<track or all tracks>, whole song"; the panel's activation of such a finding emits no
   navigation and says the view stays.
3. The MG-750 fix list gains `mgl.arr.too_many_tracks`: a text fix inserting `CHANNELS REPEAT\n` at the start of the first
   line whose first word is `TRACK`, offered only for MGL text without a `CHANNELS` statement.
4. AC-2 and AC-4 are proved by core.r6_style_bands, core.r6_genre_soft_ranges, cli.r6_critique_check and
   core.r6_critique_match (no change).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 3.25

**Primary Dependencies**: mg_core (orchestration, mgl), Qt 6 Widgets for the panel only

**Storage**: none new (the view reads stored records as before)

**Testing**: mg_core_tests programs (core.agent_findings, core.r6_mgl_fixits, core.r6_mgl_fixits_no_new_errors), mg_studio_tests (gui.agent_findings_panel.*)

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: no measurable change; support and whole-song are O(1) per finding beyond the existing note scan

**Constraints**: Qt-free core; offline; deterministic; no change to stored records or any default output other than the findings text and the fix list

**Scale/Scope**: at most 64 findings per record, as before

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Local-first, offline, deterministic core: no provider, no network; support is read from records. PASS
- III Modular engines: the fix is one more entry in the existing fixer table. PASS
- IV Verified MIDI correctness: `CHANNELS REPEAT` is the documented MG-3546 statement; the fixed plan is checked again by the test. PASS
- V Proportionate verification: targeted core and GUI tests with planted faults. PASS
- VI Honest quality: support is recorded evidence, not a quality reading; no score is invented when nothing is recorded. PASS
- VII Provenance and privacy: nothing stored or sent. PASS

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2243-mg-2243-critique-report-musician-present-continued-2-of-2-8-row-ceil/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/findings-support.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/agent_findings.h   # supportText(), NavigationTarget::wholeSong
src/orchestration/agent_findings.cpp
src/gui/agent_findings_panel.cpp                      # Support column, whole-song activation
src/mgl/fixits.cpp                                    # mgl.arr.too_many_tracks fix
tests/core_standalone/agent_findings_check.cpp        # support, whole song, planted views
tests/gui/test_agent_findings_panel.cpp               # column, no jump
tests/r6/mgl/fixits/fixit_seeds.h, results.json       # seeded overflow plans
```

**Structure Decision**: extend the existing files of MG-472 and MG-750; no new module.

## Complexity Tracking

None.
