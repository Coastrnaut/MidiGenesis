# Implementation Plan: Originality screen as a product command

**Branch**: `feat/mg-669-originality-screen` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/669-mg-669-originality-screen-as-a-product-command/spec.md`
(MG-669, R6-008; prompts docs/lab/round6/prompts.md#r6-008).

## Summary

One screen report, built once in mg_core over the existing `screenOriginality` (src/analysis/analysis.cpp, unchanged:
this feature is its product caller, claims-code item 8, RP-168), served by three thin routes: the studio command
`studio screen` (both studio hosts, `mg.studio.cli/1`), the new read-only MCP tool `score.screen`, and the GUI bundle
export (`originality_screen.json`, opt-in bundle option set by the GUI only). The report names the detector
(`near_literal_ngram`, version `mg-085/1`, n = 6), the threshold (default 0.35, status `uncalibrated` until E04; a
caller value has status `caller_set`), every compared source with its label and declared provenance (stored, not
discarded: the engine's corpus keeps only fingerprints, so the new builder keeps a parallel source table), every match
and a fixed statement that it is a near-literal screen, not a judgement of overlap risk or merit.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets; test drivers in C++ and `cmake -P` (no Python).

**Primary Dependencies**: mg_core only (analysis, workspace legacy import, export); mg_studio_cli and mg_mcp link
mg_core; the GUI change is one bundle option in the existing export call.

**Storage**: none for CLI/MCP (read-only); the GUI export writes one more JSON file into the bundle it already writes.

**Testing**: CTest `core.r6_screen` (mg_core_tests program, Qt-free), `mcp.r6_screen` (mg_core_tests program linking
mg_mcp, Qt-free), `cli.r6_studio_screen` (`cmake -P` driving `midigenesis_ws`, `midigenesis_studio_core` and the
legacy `midigenesis`, golden report).

**Target Platform**: Windows x64 native. **Project Type**: library + CLI + MCP tool.

**Performance Goals**: a screen of a 40-bar song against 3 sources well under 5 s (linear n-gram sets).

**Constraints**: offline, deterministic (byte-identical JSON), read-only, no paths in output (file name and sha256
only), no new exit codes, overlap rounded to 6 decimals.

**Scale/Scope**: at most 64 sources; manifest at most 1 MiB; labels at most 128 bytes; MCP reference melodies at most
10000 notes each.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | MSVC + CMake presets; Release build in slot, gate builds the rest. PASS |
| II Offline, deterministic core | No provider, no network; new mg_core code is Qt-free and deterministic. PASS |
| III Modular engines, safe integrations | Wraps the existing screen; MCP tool read-only with a closed schema. PASS |
| IV Verified MIDI correctness | Songs read through the existing legacy readers; no writer change. PASS |
| V Test-first, evidence | Three named tests before the code; evidence under `.autonomy/evidence/MG-669/`. PASS |
| VI Honest quality claims | Fixed statement: near-literal screen, not overlap risk or merit; threshold `uncalibrated`. PASS |
| VII Provenance, privacy, MIT | Provenance labels kept verbatim; unapproved provenance refused; fixtures written for this feature; no paths. PASS |

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/669-mg-669-originality-screen-as-a-product-command/
  spec.md plan.md research.md data-model.md quickstart.md tasks.md
  contracts/screen.md
  checklists/requirements.md checklists/build.md
```

### Source Code

```text
include/midigenesis/analysis/originality_screen.h   new: ScreenSource, screen report builder, constants
src/analysis/originality_screen.cpp                 new: builder over screenOriginality (analysis.cpp unchanged)
src/CMakeLists.txt                                  add the new mg_core source and the studio source
src/cli/studio_screen.cpp                           new: `studio screen` handler + catalog record
src/cli/studio_core.h / studio_core.cpp / studio_commands.cpp   register; pass --references/--threshold
src/mcp/inspection_tools.cpp                        new tool score.screen
include/midigenesis/export/package.h, src/export/package.cpp   opt-in BundleOptions::originalityScreen
src/gui/mainwindow.cpp                              GUI export sets the option (one line)
tests/r6_screen.cmake, tests/core_standalone/r6_screen_check.cpp, tests/core_standalone/r6_mcp_screen_check.cpp
tests/cli/studio/screen/r6_studio_screen.cmake, tests/cli/CMakeLists.txt, tests/fixtures/r6_screen/*
docs/mcp/tool-catalog.md, tests/fixtures/mcp/interop/tools.catalog.txt, tool-count docs/tests the build names
docs/lab/reference/cli/command-catalog.md (regenerated if the catalog test requires it)
```

**Structure Decision**: same layering as MG-668 (core builder, thin studio and MCP wrappers).

## Design

- Core: `originalityScreenJson(candidate, sources, threshold, thresholdStatus)` builds a `ReferenceCorpus` from each
  source's lines (`corpus.add` with the declared provenance, so the shipped approval rule refuses anything but
  `original` or `approved:<note>`), keyed by an internal index; calls `screenOriginality`; maps every match back to
  {source label, provenance, reference line}. `screenLinesOf(Composition)` gives the top line (highest pitch per onset)
  of every pitched track, the same reduction the screen applies to the candidate. Empty sources: outcome
  `not_screened`.
- CLI: `studio screen (--score|--input|--project) --references FILE.json [--threshold X]`. Manifest
  `midigenesis.screen_references/1` {schema, sources:[{label, provenance, file}]}; files resolve relative to the
  manifest's folder; MGL files are realised with seed 1. Errors: `studio.usage.references` (2, missing),
  `studio.usage.threshold` (2), `studio.io.references` / `studio.io.reference` (3), `studio.parse.references` (4),
  `studio.validation.source` (5, label or provenance). Verdict `hit` | `clear` in `result.outcome`.
- MCP: `score.screen` = target schema + `references` (1..64 of {label, provenance, notes[{pitch,start,duration}]}) +
  optional `threshold` (0..1]; output {revision, screen}. Read-only; tool count +1.
- GUI export: `BundleOptions::originalityScreen` (default false; GUI sets true) writes `originality_screen.json` with
  no sources (`not_screened`) until a reference picker exists.

## Traceability

| Spec item | Test | Evidence |
|---|---|---|
| US1 scenarios 1-5, 7; FR-001..007, FR-011 | `cli.r6_studio_screen` | golden `tests/fixtures/r6_screen/golden_screen.json`; log under `.autonomy/evidence/MG-669/` |
| US1 scenario 6 (usage 2, I/O 3, parse 4, validation 5) | `cli.r6_studio_screen` | same log (one line per negative case) |
| US2 scenarios 1-3; FR-009 | `mcp.r6_screen` | log under `.autonomy/evidence/MG-669/` |
| US2 scenario 4; SC-005 | `mcp.r6_screen` + existing catalog tests (`docs/mcp/tool-catalog.md`) | catalog diff in the feature commit |
| US3 scenarios 1-4; FR-002..008, FR-010 | `core.r6_screen` | log under `.autonomy/evidence/MG-669/` |
| FR-012, FR-013 | Qt-free core build (gate), `governance.qt_free_core`; no network code added | gate log |

Evidence per test: command, exit code, log sha256 and revision in `.autonomy/evidence/MG-669/`.

## Assumptions

- A1 Detector version label `mg-085/1` names the shipped MG-085 fingerprint (n = 6, intervals clamped to +/-12,
  duration-ratio classes); any change to that fingerprint must bump it.
- A2 The CLI takes several sources through one manifest because studio options are single-valued (reversible).
- A3 The GUI export runs the screen with no sources (reported `not_screened`); a GUI reference picker is a later item
  (reversible lead decision).
- A4 MCP references are inline notes, since MCP tools never take file paths.
- A5 `score.screen` lives with the read-only inspection tools; it is not added to any role subset (the role subsets'
  20-tool limit is untouched).

## Known issues

- MEDIUM (analyze I1): foundational tasks T003-T005 carry [US3] because the engine report is the US3 deliverable.
- MEDIUM (analyze E1): FR-012 offline holds by construction (no network code added); no separate task.
- LOW (analyze E2): the 5 s goal is bounded only by the ctest TIMEOUT.

## Complexity Tracking

None.
