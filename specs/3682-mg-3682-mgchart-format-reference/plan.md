# Implementation Plan: Normative MGChart format reference (MG-3682)

**Branch**: `feat/mg-3682-format-ref` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3682-mg-3682-mgchart-format-reference/spec.md`

## Summary

Write one normative document, `docs/mgl/chart.md`. It defines MGChart text for both dialects and CHART 1, 2 and 3:
a shared-syntax section, a timing section, a precedence section, a refusal section, and one level-3 entry per MG-3674
catalogue id (50). The content comes from the product's reader, expansion and check: `chart_reader.cpp`,
`chart_expand.cpp`, `chart_codes.cpp`, `chart_diagnose.cpp` and `chart_check.cpp`. No product file changes.

A Qt-free core test, `core.chart_reference`, makes three checks:
- the reference's entry ids against `mg::chart::nollm::catalogue()`, exactly once each, naming every missing,
  duplicated and unknown id;
- the leading word of each catalogue form inside its entry;
- three planted references, each refused.

It also builds the reference's labelled example charts and compares the stated facts.

## Technical Context

**Language/Version**: C++20 (test only); Markdown (reference)

**Primary Dependencies**: mg_core only (`midigenesis/mgl/chart.h`, `chart_check.h`, `nollm.h`); no Qt

**Storage**: the source file `docs/mgl/chart.md`, read by the test from the path CTest passes; planted copies are
written in the test's own build folder

**Testing**: CTest `core.chart_reference` through `mg_core_tests` (label tier_gate by default; no `history` or `full`
label)

**Target Platform**: Windows x64 of record; Linux and macOS CI build the same test

**Project Type**: documentation plus a library test

**Performance Goals**: the test runs in under 10 seconds

**Constraints**: no product behaviour, MIDI byte, diagnostic code, prompt guide or sheet hash changes; the reference
reads plainly (no regex knowledge needed, CLAUDE.md readability rule)

**Scale/Scope**: 50 entries, about 6 labelled examples, one test file, one CMake registration

## Constitution Check

- I Native toolchains: C++/CMake test in the existing core test program. Pass.
- II Offline deterministic core: the test links mg_core only, with no Qt, network or clock. Pass.
- III Modular engines: no new module edge. The test uses public mg_core headers. Pass.
- IV Verified MIDI correctness: the examples build real charts and compare built events. No MIDI byte changes. Pass.
- V Proportionate verification: one focused test, run as a targeted test, then the product guards (tests/ changed).
  Pass.
- VI Honest claims: the reference states only behaviour the test or the product shows. Research's re-derivation (SC-003)
  is recorded as research's judgement, not claimed here. Pass.
- VII Provenance and licence: original text only, with no copied music. The guide wording is not copied in bulk. Pass.
- Docs file count: one new tracked docs file (`docs/mgl/chart.md`). The docs tree stays inside the 40-file rule's
  intent, and no other docs file is added. Pass (recorded decision).

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3682-mg-3682-mgchart-format-reference/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/reference-layout.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
docs/mgl/chart.md                    the normative reference (new)
docs/mgl/README.md                   one pointer line to chart.md
tests/core/test_chart_reference.cpp  core.chart_reference (new)
tests/core/CMakeLists.txt            registration
```

**Structure Decision**: The reference sits beside the MGL reference in `docs/mgl/`. The test sits with the other
Qt-free chart and nollm tests in `tests/core/`. No `src/` file changes.

## Complexity Tracking

None.
