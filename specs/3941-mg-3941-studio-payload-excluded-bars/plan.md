# Implementation Plan: Payload inspector lists the bars left out of the request

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3941-mg-3941-studio-payload-excluded-bars/spec.md`

## Summary

Give the MG-487 payload inspector an optional excluded-bars source. On each re-render the dialog asks the source for
the core MG-2531 listing and the request's context (same sharing choices as the payload), runs the core
`checkExcludedBars` against that context, and shows the rows and the core summary in a section below the payload text.
A failed listing or a failed check shows its message and disables Send (fail closed). No source: the dialog is as before.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets (studio only); mg_core `mg::ai::excludedBars`, `checkExcludedBars`,
`ExcludedBarListing` (include/midigenesis/ai/excluded_bars.h) used as they are
**Storage**: none
**Testing**: QtTest offscreen, new `tests/gui/test_payload_inspector_excluded.cpp` (tests/gui glob, mg_studio_tests);
planted song and scopes; the payload renderer is a local stand-in (no server, no network)
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: listing and check run on each re-render; 40 rows render without a visible delay (< 100 ms)
**Constraints**: mg_core stays Qt-free (no core change); nothing sent; payload text unchanged
**Scale/Scope**: one dialog extension, one test file

## Constitution Check

- I Native toolchains: MSVC + CMake, no new tool. PASS
- II Local-first, offline, deterministic core: no core change, no network. PASS
- III Modular engines, safe optional integrations: optional source; without it the dialog is unchanged. PASS
- IV MIDI correctness: no MIDI change. PASS
- V Proportionate verification: one offscreen test file covering every FR and SC; the existing inspector test stays. PASS
- VI Honest quality: the list is shown only after the core check passes; otherwise a plain failure message. PASS
- VII Provenance, privacy, licence: bar numbers and the request's own track references only; nothing leaves. PASS
- Offline default / consent: Send stays the person's explicit action; a failed check removes it. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3941-mg-3941-studio-payload-excluded-bars/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/excluded-bars-section.md
└── checklists/requirements.md, privacy.md

src/gui/payload_inspector.h      # ExcludedBarsInput, ExcludedBarsSource, setExcludedBarsSource, accessors
src/gui/payload_inspector.cpp    # section widgets, row wording, check, Send gating
tests/gui/test_payload_inspector_excluded.cpp   # new offscreen test
```

**Structure Decision**: studio-only change in the existing dialog files; no new library or target.

## Complexity Tracking

None.
