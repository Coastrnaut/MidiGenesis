# Implementation Plan: Cross-genre CHART profile from human-song ranges (MG-3706)

**Branch**: `feat/mg-3706-3707-cross-genre-chart` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3706-mg-3706-cross-genre-chart-profile/spec.md`; frozen rules
research-lakh.md (sha256 4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91) sections 3, 4 and 9.

## Summary

Add a fourth kind of weight profile, the **range profile**: per genre, 3-8 one-sided terms whose bounds are the
human-transcription P5 or P95 from MG-3705's aggregate Lakh statistics (folds 1-4), each flat at 1 on its good side and
falling to 0 over one IQR beyond the bound. Three pieces of Qt-free core code feed it: a C0-C10 damaging-edit operator
library that uses MG-3704's shared lead-lane rule (`mg3706-highest-median-30pct-v1`), a metric screen applying research's nine rules, and a builder that turns a
pre-dated declaration plus the statistics and the screen record into a pinned `mg.range_profile/1` resource. A `studio
range` command group (variants, screen, build) exposes them. Existing profiles and metric values stay byte-identical;
suggest refuses range profiles; MG-3707 adds the optimisation refusal and the composite gate.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang on the development platforms)

**Primary Dependencies**: mg_core only (analysis, midi, core json/sha256); the studio CLI for the command group. No Qt
in core, no new third-party code, no Python.

**Storage**: files. Pinned resources in `resources/analysis/range/` (declaration) and `resources/analysis/profiles/`
(range profiles), registered in `resources/MANIFEST.json`. Variants, scored tables and screen inputs from real data
live only in MidiGenesis-tmp.

**Testing**: CTest with C++ check executables under `tests/analysis/` on synthetic MIDI, planted statistics, planted
declarations and planted scored tables; a migration test with pinned pre-feature goldens of the existing profiles.

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (CI).

**Project Type**: library (mg_core) plus CLI (`midigenesis studio range ...`).

**Performance Goals**: SC-008: 6,600 variants in under 10 minutes at 8 jobs in one process; a scored table screened in
under 1 minute.

**Constraints**: deterministic byte-identical outputs; offline; no dataset content in the repository; existing metric
values and profiles unchanged; Qt-free core (configure-time link-closure guard and `governance.qt_free_core`).

**Scale/Scope**: ~130 registered metrics screened per genre; up to ~15 genres, of which about 5-6 are expected to be
profile-eligible; check sets of 200 files x 11 operators x 3 seeds.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | Pass | C++20/CMake only; no platform code; Windows outputs unchanged on other platforms. |
| II Offline deterministic core | Pass | Qt-free mg_core; seeded counter-based draws from sha256; byte-identical reruns tested. |
| III Modular, optional integrations | Pass | The dataset is never read by the build or tests; it is an owner-approved, optional offline input (owner amendment 2026-12-18), used only through MG-3703/3704 tables in MidiGenesis-tmp. |
| IV Verified MIDI correctness | Pass | Variants are written through the existing MIDI writer and re-read in tests; malformed inputs produce a failed row, never a crash. |
| V Proportionate verification | Pass | Focused check executables plus the migration test; the batch gate runs the product guards. |
| VI Honest quality | Pass | Every range result says "outside the human range, not a quality measure"; no optimisation until MG-3707 passes. |
| VII Provenance and licence | Pass with hold | Attribution in every profile; CD2C labels are research-only/non-commercial, so range profile resources are held from release packaging until research and the owner resolve it (constitution VII "unresolved items are held from release"). |
| CLAUDE.md: Lakh rule | Pass | No Lakh file, path list or per-song row committed; aggregates with attribution only; no optimisation before the gameability check passes; one-sided terms only. |

Post-design re-check: unchanged (Pass; VII hold recorded in research.md R8).

## Project Structure

### Documentation (this feature)

```text
specs/3706-mg-3706-cross-genre-chart-profile/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── cli.md              # studio range variants | screen | build
│   └── documents.md        # mg.range_declaration/1, mg.range_profile/1, mg.range_screen/1, variant list
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/
├── edit_operators.h        # C0-C10 and variant rows (new); the lead-lane rule is MG-3704's shared function
├── range_profile.h         # declaration, statistics reader, screen, builder, term score (new)
└── analysis.h              # WeightProfile gains range fields; termFit/compositeScore range branch
src/analysis/
├── edit_operators.cpp      # new
├── range_profile.cpp       # new
├── analysis.cpp            # range branch only; built-in and banded paths untouched
└── chart_analysis.cpp      # reports range terms and the disclaimer
src/cli/studio/studio_range.cpp   # new command group (variants, screen, build)
src/cli/suggest.cpp               # "Range profiles unsupported"
resources/analysis/range/declaration-v1.json        # research's declaration (content from research)
resources/analysis/profiles/range-<genre>-v1.json   # built after MG-3705 (one per eligible genre)
resources/MANIFEST.json
tests/analysis/
├── edit_operators_check.cpp
├── range_profile_check.cpp
├── range_migration_check.cpp      # existing profiles byte-identical vs pinned goldens
└── CMakeLists.txt
tests/resources/analysis/range/    # synthetic MIDI, planted statistics, declaration, scored tables, goldens
```

**Structure Decision**: two new core units beside `profile_calibration.cpp` (MG-3683) in `src/analysis`, one studio
command file, and resources under the existing pinned-resource manifest. The range kind is a separate branch inside
`termFit`/`compositeScore`, selected only when the profile carries range terms, so built-in and banded profiles take
exactly the code paths they take today.

## Phases

- **Phase 0** (research.md): decisions R1-R10.
- **Phase 1** (data-model.md, contracts/, quickstart.md): entities, the four documents, the CLI, validation scenarios.
- **Implementation order** (tasks.md): migration goldens first; operators (lead rule reused from MG-3704); profile kind and scoring;
  screen; builder; CLI; suggest refusal; declaration resource (as soon as research hands it over, before MG-3705
  computes statistics); profiles built only after MG-3705 lands.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Operator library in this feature, not MG-3707 | Screen step 5 (research-lakh.md 3.5) needs C1-C10 per metric before any profile exists | Placing it in MG-3707 creates a cycle (3707 depends on 3706); porting r7i_ops.py as Python is barred |
| Unknown term scores 0 (unlike existing profiles' renormalisation) | Section 9: unknown counts as 0; otherwise making a metric unknown could raise the score | Renormalising lets an edit that breaks a precondition raise the composite |
