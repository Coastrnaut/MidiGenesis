# Implementation Plan: Recipe lifecycle and promotion

**Branch**: `round8/mg-1068-1069-recipes` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1069-mg-1069-recipe-lifecycle-promotion/spec.md`

## Summary

A Qt-free lifecycle library beside the MG-1068 recipes (`recipe_lifecycle.h/.cpp` in mg_core) owns the closed
documents (`mg.recipe.lifecycle/1` table, `mg.recipe.decision/1`, `mg.recipe.callers/1`, `mg.recipe.migration/1`),
the status and grade sets, staleness, transition rules and the decision rules as pure functions over an evidence
summary. All writes go through the experiment kit: two new `mg_evidence kit` commands (`recipe-decide`,
`recipe-callers`) read the MG-1044 run folder with the kit's own index, attempts and path-escape readers, check every
indexed file's size and sha256, re-read each composed MIDI with the core SMF reader, build the evidence summary, call
the library, then write the decision record (no overwrite) and replace the table atomically. The product gains only a
read-only `midigenesis recipes status`. Tests: a core check with planted decisions, kit command tests over temporary
run folders built from `midigenesis recipes compose` output, and the MG-1068 oracle cross-checking the same files.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang dev)

**Primary Dependencies**: mg_core (MG-1068 `recipes.h`, `core/json.h`, sha256, `midi/smf.h` reader); mg_evidence_lib
(MG-1044 `kit/records/record.h`: `readIndex`, `readLedger`, `escapesRoot`, `listingSha256`; MG-1042 `saveAtomic`,
`EvidenceError` exit mapping); `cli::OptionTable` for `recipes status`

**Storage**: files named on the command line only (table, run folder, decision record, caller map, migration file)

**Testing**: `core.recipe_lifecycle` (library rules, planted documents), `evidence.r8_kit_recipe_<mode>` (MG-1044 script-test pattern, kit commands over
temporary run folders; fixtures composed by the built `midigenesis`), `cli.recipes_status*`; regression: MG-1068
`recipe` tests, `^evidence\.kit` tests, `^(governance|docs)\.`

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library + evidence tool commands + read-only CLI subcommand

**Performance Goals**: a decision over a run of 15 songs completes in < 5 s; status listing < 100 ms

**Constraints**: Qt-free core, no network or provider, no clock or user name read (FR-016, FR-018), no deletion
(FR-013), no score field anywhere (FR-004), MG-1044 run-folder rules (path escape exit 7, no overwrite)

**Scale/Scope**: 1 header + 1 source in core, 1 kit source + one registration line, `recipes status` in the existing
CLI source, 3 test programs, small fixtures

## Constitution Check

| Principle | Check |
|-----------|-------|
| I Native toolchains | C++/CMake only; no Python. Pass. |
| II Local-first, offline, deterministic | Inputs only from named files; date and reviewer are arguments; byte-identical reruns (SC-005). Pass. |
| III Modular engines, safe integrations | Library is pure; only kit commands write; product is read-only. Pass. |
| IV Verified MIDI correctness | Evidence MIDI re-read by the core reader in the decision, and by the independent MG-1068 oracle in tests. Pass. |
| V Test-first, evidence | Planted decision table written first; decision records are the evidence. Pass. |
| VI Honest quality | Technical grade labelled "not listening-validated"; listening grade refused without a listening reader; no universal score. Pass. |
| VII Provenance, privacy, license | Records hold hashes, ids and the reviewer id given; no machine identity, no secrets. Pass. |
| Qt-free core | recipe_lifecycle.cpp in mg_core, guarded by `governance.qt_free_core`. Pass. |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/1069-mg-1069-recipe-lifecycle-promotion/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lifecycle-api.md, kit-recipe-commands.md, recipes-status-cli.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/generators/recipe_lifecycle.h   (new, contract)
src/generators/recipe_lifecycle.cpp                 (new)
src/cli/recipes_cli.cpp                             (recipes status)
tools/evidence/kit/recipes/recipe_decide.cpp        (new: kit recipe-decide, kit recipe-callers)
tools/evidence/kit/kit_commands.cpp                 (one registration line) ; tools/evidence/CMakeLists.txt (source)
tests/core_standalone/recipe_lifecycle_check.cpp    (new, core.recipe_lifecycle)
tests/evidence/kit/recipes.cmake (+ tests/evidence/kit/recipes/ fixtures: migration approval, caller files), registered in tests/evidence/CMakeLists.txt
tests/generators/CMakeLists.txt                     (registrations)
```

**Structure Decision**: the lifecycle library sits beside `recipes.cpp`; the writing commands are kit commands so
"promotion writes through the kit" holds and the product never writes lifecycle state.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|------|------------|--------------------------------------|
| Separate kit commands for writes | Plan scope: promotion writes through the kit; product stays read-only | A product `recipes promote` would duplicate run-folder integrity rules outside the kit |
| Evidence summary struct between kit and core | Core stays file-free and testable with planted summaries | Letting core read run folders would put file I/O in mg_core |
