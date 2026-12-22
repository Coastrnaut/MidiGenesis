# Implementation Plan: MG-3385 Explicit metre or length overrides a preset default

**Branch**: `feat/r7-g096-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The prompt reader records where the metre came from (digits or a genre word) and reads lengths in number words; a new
brief's plan saves a per-control source map; generate --prompt keeps a stated metre and length against a hand-chosen
preset, labels the waltz word as inherited and prints one sources line last.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core ai (prompt compiler, plan JSON), CLI generate | **Storage**: plan JSON
optional "sources" | **Testing**: `mg_core_tests control_sources_check`, CLI regex tests | **Constraints**: new briefs only
(ConstraintSet::newBrief); stored briefs replay byte-identically; offline | **Scope**: ~150 lines

## Constitution Check

- Qt-free core: ai is mg_core. PASS. Offline: no provider. PASS.
- Fixture preservation: new plan field optional and written only for new briefs; no golden plan comes from a new brief (goldens come from stored fixtures or Round1 readings). The one changed printed line (waltz word) has no golden or regex test (grep of tests/: only `cli.prompt_fields.meter_flag_wins`, whose override branch is unchanged). PASS.
- Interfaces: no new command, flag or schema id; one optional plan field and one printed line. PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h          ConstraintSet::meterSource, proseDurationSeconds/Text; SongPlan::sources; readAsNewBrief; sourcesLine
src/ai/ai.cpp                        compilePrompt (meterSource, number words), planFromConstraints (sources), planToJson/planFromJson, readAsNewBrief, sourcesLine
src/cli/main.cpp                     generate: readAsNewBrief, --preset keeps stated metre/length, waltz line, sources line last
tests/core_standalone/control_sources_check.cpp   backlog.mg3385.ac01_explicit_metre, ac02_inherited_metre, ac03_length_from_words
tests/cli/CMakeLists.txt             cli.mg3385.waltz_inherited_line, cli.mg3385.explicit_metre_over_preset, cli.mg3385.sources_line
tests/governance/gate_core_step/core-step-dropped-tests.tsv   three sorted rows (shared file)
```

## Complexity Tracking

None.
