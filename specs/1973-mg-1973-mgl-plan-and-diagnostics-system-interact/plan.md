# Implementation Plan: transition information report (MG-1973)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A read-only CLI check `midigenesis mgl transitions <path>...` and a Qt-free core function that, per plan, lists the
section changes and whether a `transition`-category engine plays on either side. Plans are read with `mgl::parseAny`
(include/midigenesis/mgl/parser.h, text or JSON) and validated with the shared validator (`mgl::checkPlan`,
src/mgl/editor.cpp); nothing is compiled. The category comes from `GeneratorRegistry::builtin().info(id).category`
(registered in src/generators/catalog.cpp, e.g. `riser_build`, and src/generators/transition_generation.cpp).

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (mgl, generators), midigenesis CLI · **Storage**: reads
files only; optional `--out` file · **Testing**: CTest `mg_core_tests` check + CLI test · **Target Platform**: Windows x64
record; Linux/macOS dev · **Project Type**: library + CLI · **Performance Goals**: 1,000 plans < 60 s ·
**Constraints**: read-only; exit 0 for findings; no quality claim · **Scale/Scope**: 1 core file, 1 CLI subcommand, 2 tests

## Constitution Check

| Principle | Result |
|---|---|
| I Qt-free core | pass: report logic in src/mgl (mg_core), CLI only formats |
| II Offline deterministic | pass: sorted inputs, no compile, no network |
| VI Honest quality | pass: information only, no quality wording; frozen E17 record not read or changed |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/mgl/transition_report.h   # TransitionEntry, TransitionReport, transitionReport(doc, registry), reportJson
src/mgl/transition_report.cpp                 # new (glob picks it up; re-run the configure preset)
src/cli/mgl_cli.cpp                           # dispatch `if (sub == "transitions") return cmdTransitions(a);` near line 1220, usage text
tests/mgl/transition_report_check.cpp         # cases detect, none, one_section, muted, invalid
tests/mgl/CMakeLists.txt                      # mgl.transition_report
tests/cli/... (mg_mgl_cli helper)             # cli.mgl_transitions_set (3 plans, exit 0, names 2), cli.mgl_transitions_out_refused
tests/fixtures/mgl/mg1973/                    # with_riser.mgl, none_a.mgl, none_b.mgl, one_section.mgl, muted_riser.mgl, invalid.mgl
```

## Design notes

- Per plan: `doc.sections` in written order; changes = neighbouring pairs. For each track and section: engine = the
  track's `SectionOverride` for that section (`overrides`, ast.h line ~237) if present and not `mute`, with its `engine`
  if set else the track's ENGINE; a muted override means the track does not play there. Section S "has a transition" when
  any playing track's engine has category `transition`. Change (A,B) carries one when A or B has one; the entry lists
  the engines.
- Status: `checkPlan` errors → "not checked" with the first error code; parse failure likewise.
- Inputs: files and folders (recursive `*.mgl`, `*.json`, sorted by generic path string). `--json` prints
  `mg.transition_report/1`; `--out <file>` writes it, refused (usage error, exit 2) when equal to an input path after
  canonicalisation. Exit 0 otherwise.
- Text wording: "<file>: no transition at any of its N section changes (information)"; summary line
  "songs N, with a transition A, without B, not checked C". No words like better/worse/quality.
- E17: tests use only mg1973 fixtures; the plan does not open the E17 folders.
- Proposed split (spec Notes): planner placement of transitions (AI plan prompt in src/ai/ai.cpp `planSystemPromptFor`
  and plan writers) is out of this id; needs research ruling on prompt versions.

## Planted faults (for tasks)

- F1: muted overrides counted → case muted fails.
- F2: only the section before the change is looked at → case detect fails (riser in the later section).
- F3: a song with none returns exit 1 → cli.mgl_transitions_set fails.

## Complexity Tracking

None.
