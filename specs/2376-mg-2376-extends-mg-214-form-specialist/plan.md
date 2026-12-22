# Implementation Plan: Form returns across instruments, open prechorus endings and labelled form estimates (MG-2376)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2376-mg-2376-extends-mg-214-form-specialist/spec.md`

## Summary

Three independent additions to the passed MG-214 form specialist. (1) A cross-track theme-return measurement in
`src/analysis/adherence/` (Qt-free) used by the MG-271 structure adherence as a new soft item `section.theme_return`
when a JSON brief section states `theme_return`. (2) A fifth form device `open` in
`src/orchestration/specialists/form_specialist.cpp`: a plan revision that gives the target section its own copy of its
harmony ending on `V` with a half-cadence goal, confirmed by dry run. (3) A fixed `metrics_label` in
`formReviewToJson`, asserted by a new form test. No metric registry row, no metric value change, nothing the CHART reads.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang and AppleClang CI)
**Primary Dependencies**: mg_core only (analysis, mgl, orchestration); no Qt in the product code; tests use the existing
`mg_core_tests` standalone driver and the QtTest unit suite
**Storage**: none new (briefs and plans are inputs; candidates are in-memory plan revisions)
**Testing**: CTest; new `backlog.r8_103.ac01..ac03` (standalone checks in `tests/core_standalone/`, registered in
`tests/adherence.cmake`), plus the existing `OrchForm` QtTest cases unchanged
**Target Platform**: Windows x64 of record; Linux and macOS dev
**Project Type**: desktop application with CLI (`midigenesis adherence`)
**Performance Goals**: theme-return item over a 200-bar, 16-track score in under 1 s (pair count <= 256 per section)
**Constraints**: offline, deterministic, Qt-free core, outputs unchanged when the new fields are absent
**Scale/Scope**: about 3.5 h total; split proposal below

## Constitution Check

- I Native toolchains: no new toolchain; CMake only. PASS
- II Local-first, offline, deterministic core: all three parts are pure functions of the score/plan; no provider. PASS
- III Modular engines, optional integrations: new device added beside the four MG-214 devices; no engine removed. PASS
- IV Verified MIDI correctness: AC-2 is asserted on the exported song.mid bytes through the existing SMF writer. PASS
- V Proportionate, honest verification: each AC has a planted fault (MG-214 behaviour restored) that must fail. PASS
- VI Honest, measurable quality: AC-3 labels registry values as estimates; no new quality claim. PASS
- VII Provenance, privacy, licence: original inline fixtures only. PASS
- Evaluation rules (lead brief): metric values and stored scores unchanged; no registry rows; CHART untouched. PASS

## Project Structure

### Documentation (this feature)

```text
specs/2376-mg-2376-extends-mg-214-form-specialist/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/form-extensions.md
├── checklists/requirements.md, checklists/form.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/structure_adherence.h   # SectionRequest gains std::optional<std::string> themeReturn
src/analysis/adherence/theme_return.cpp (new)        # crossTrackReturn(): best (source, carrier) pair, MG-214 event rule
src/analysis/adherence/brief_parse.cpp               # sectionFrom(): accept "theme_return" (string <= 64), known-field set
src/analysis/adherence/structure_adherence.cpp       # evaluateStructureAdherence(): emit section.theme_return; validate label
include/midigenesis/orchestration/form_specialist.h  # FormDevice::Open, name "open"; FormReview unchanged
src/orchestration/specialists/form_specialist.cpp    # proposeForm() open branch; formReviewToJson() metrics_label
src/analysis/CMakeLists.txt (or the mg_core source list that holds adherence/*.cpp)  # add theme_return.cpp
tests/core_standalone/mg2376_form_extensions_check.cpp (new)  # ac01 (adherence), ac02 (open + song.mid), ac03 (label)
tests/adherence.cmake                                  # register backlog.r8_103.ac01..ac03
docs/cli/README.md#adherence                           # document theme_return
```

**Structure Decision**: the cross-track measurement lives in analysis (below orchestration), so adherence does not
depend on orchestration; it re-implements the MG-214 event rule (bar index in section, offset in bar, pitch minus the
track's lowest pitch in the section) and a parity check proves it equals `formSectionSimilarity` for single-track
fixtures.

## Phase notes

- Brief JSON: `sectionFrom()` in brief_parse.cpp holds the known-field set at line 63; `theme_return` is added there and
  parsed like `motif_return` (string, <= 64 chars). Label resolution (unknown, same or later section) happens in
  `evaluateStructureAdherence` against the request's own section labels and is a `adherence.bad_request` error, which
  `adherence_cli.cpp` already maps to exit 5.
- The item uses the existing `add(...)` lambda: constraint `section.theme_return`, hard = false, requested
  "return of <label>", actual "returns on <carrier> (from <source>), similarity 0.9xxx[, exact]" or "absent (best
  <carrier>/<source> 0.xxxx)" or "no pitched notes".
- Open device: `formDeviceFromName("open")`; checks in order: target not last plan section; section has a harmony
  (SectionStmt.harmony, else the plan's "main"); last expanded harmony bar's chord rooted on the key tonic (roman `I`/`i`
  or an absolute chord whose root pitch class equals the key tonic); locks (Section.locked, HarmonyStmt.locks covering
  the last bar) refuse with `orch.form.locked`. Revision: copy the HarmonyStmt to `<name>_open_<section>`, set its last
  bar's chords to {"V"}, append CadenceGoal{"half", lastBar}, point the target SectionStmt at it. Confirmation reuses
  `detail::planDryRun` and the climax branch's "notes outside the changed sections are identical" loop; the realised
  last chord of the section is read from `Composition::chords` (the ChordEvent starting last inside the section) and
  its root parsed with the theory chord-symbol parser.
- metrics_label: one line in `formReviewToJson`; the label key is new and additive.

## Splits (proposed)

The ACs share no code: MG-2376a AC-1 (adherence, 1.5 h), MG-2376b AC-2 (open device, 1.5 h), AC-3 (0.5 h) with
either. Under the 3 h limit as one group item if built together.

## Complexity Tracking

None.
