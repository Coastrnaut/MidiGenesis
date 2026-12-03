# Implementation Plan: MG-634 Prompt aliases and analysis profiles

**Branch**: `feat/mg-634-aliases` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/634-mg-634-prompt-aliases-and-analysis-profiles/spec.md`

## Summary

Replace the hard-coded 17-entry substring genre list in `ai::compilePrompt` with a Qt-free, deterministic preset alias
resolver in mg_core (`gen::resolvePromptPreset`) built from every preset's id and display name plus a curated synonym
table; whole-word matching after normalisation; earliest-then-longest wins; other matches reported; a fallback that is
always announced. The command line prints the resolution, a new `midigenesis aliases [--resolve TEXT]` command lists
the table and explains a prompt, and the simple studio request builder exposes the resolution. In analysis, every
preset in the catalogue gets a weight profile with a recorded basis (authored, derived from a named authored profile,
or neutral); `weightProfileFor` resolves any preset id; `midigenesis analyze` reports the profile source and basis,
announces the default and reports unknown names.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX); Python 3 only for existing doc checkers

**Primary Dependencies**: mg_core (generators, ai, analysis); midigenesis CLI; mg_qtsupport/GUI untouched except an
optional status line in the simple compose page (see research R6)

**Storage**: N/A (static tables in code); no project, workspace or schema change

**Testing**: CTest. New Qt-free check `core.preset_aliases` (alias table invariants, acceptance words, negative cases,
coverage of all 57 presets by aliases and by weight profiles); new CLI tests `cli.aliases`,
`cli.aliases_resolve_*`, `cli.prompt_preset_*`, `cli.analyze_profile_*`; regressions `test_analysis`,
`core.genre_presets`, `cli.*`, `mcp.*`, `benchmark.*`, orchestration lead-composer tests, shell simple tests

**Target Platform**: Windows x64

**Project Type**: desktop application with a Qt-free core library and CLI

**Performance Goals**: resolve a 4000-character prompt in under 5 ms (tokens x table size, ~1k words x ~150 phrases)

**Constraints**: existing 15 authored weight profiles unchanged (values and order); fallback preset stays
progressive_trance; no network; prompt text never logged

**Scale/Scope**: 57 presets, ~150 alias phrases, 57 weight profiles

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain | Pass: C++20/CMake presets only |
| II. Local-first, offline, deterministic core | Pass: static tables in mg_core; deterministic; no network; resolver is pure |
| III. Modular engines, safe integrations | Pass: no engine change; provider planning untouched |
| IV. Verified MIDI correctness | Pass: no MIDI path change; composed songs for newly matched presets still pass existing compose validation |
| V. Test-first | Pass: core check and CLI tests written first; red-phase log under `.autonomy/evidence/MG-634/` |
| VI. Honest quality, no unsupported claims | Pass: derived/neutral weights labelled as such; weights are guards, not quality judgements |
| VII. Provenance, privacy, license | Pass: no prompt text persisted or logged; research evidence cited (EP-13, F1/F2, paper X2) |
| Studio 2.0 durable composition | Pass: no mutation path; generation still goes through the existing request paths |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/634-mg-634-prompt-aliases-and-analysis-profiles/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli-and-core.md
├── checklists/requirements.md, checklists/aliases.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/preset_alias.h   # NEW: PresetAlias, PresetResolution, presetAliases(), resolvePromptPreset()
src/generators/preset_alias.cpp                  # NEW (needs `cmake --preset` re-run: glob)
include/midigenesis/ai/ai.h                      # ConstraintSet::presetResolution; FallbackReport::presetNote
src/ai/ai.cpp                                    # compilePrompt uses the resolver; planWithFallback sets presetNote
include/midigenesis/shell/simple.h, src/shell/simple.cpp   # optional out-param with the resolution
include/midigenesis/analysis/analysis.h          # WeightProfile::basis; presetWeightProfiles()
src/analysis/analysis.cpp                        # derived/neutral profiles for every preset; weightProfileFor fallthrough
src/cli/main.cpp                                 # generate prints resolution; `aliases` command; analyze source/basis/note
tests/core_standalone/preset_aliases_check.cpp   # NEW Qt-free check
tests/CMakeLists.txt                             # register core.preset_aliases and CLI tests
docs/guides/prompt-aliases.md                    # NEW, generated from `midigenesis aliases` output
docs/round5/research/prompt-aliases.md           # NEW design note: evidence, derivation table, limits
```

**Structure Decision**: the resolver lives with the preset catalogue in `generators` because it is a view over
`genreProfiles()`; `ai::compilePrompt` and the CLI consume it. Weight derivation lives in `analysis` next to the
authored profiles.

## Complexity Tracking

None.
