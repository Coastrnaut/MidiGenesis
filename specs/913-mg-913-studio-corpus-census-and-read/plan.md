# Implementation Plan: `studio corpus census/read/taxonomy/holdout-verify` and the attribute sidecars

**Branch**: `feat/mg-913-916-corpus-runner-build` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/913-mg-913-studio-corpus-census-and-read/spec.md`

## Summary

Five songless studio commands (`corpus census`, `corpus read`, `corpus attributes`, `corpus taxonomy`,
`corpus holdout-verify`) over a new Qt-free mg_core module that ports scripts/experiments/corpus.py: the source-list
loader with its six readers, duplicate and conflict handling and census; the rule r6-attr-1 sidecar regeneration and
check; the MG-739 diagnostic taxonomy with its redaction guard and markdown; and the MG-776 seal verification. A CMake
governance check keeps one reader of corpus_sources.json. Equivalence is proven on planted roots and the MG-739/MG-776
stand-ins against outputs produced once by corpus.py, and on the recorded development sources only as the committed
census and taxonomy counts (I-intermediates).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 only for the one-off oracle run recorded in
equivalence.md
**Primary Dependencies**: mg_core (`core/json.h`, `core/project.h` sha256Hex and readText, `analysis/py_json.h` for
the Python file formats and round(x, 6), `core/platform.h` runCommand for the three read-only git queries),
mg_studio_cli (command registry)
**Storage**: files under `--root`; committed planted fixtures under tests/fixtures/r7/corpus
**Testing**: mg_core_tests case `r7_corpus_check` (CTest core.r7_corpus, core.r7_corpus_taxonomy); cmake -P scripts
cli.r7_corpus and cli.r7_corpus_holdout_verify on both studio hosts; cmake -P governance.r7_corpus_single_reader
**Target Platform**: Windows x64 (primary); Linux through the same portable code (git through the platform seam)
**Project Type**: CLI command family in a native desktop application
**Performance Goals**: census over the recorded development sources under 60 s (SC-006)
**Constraints**: Qt-free core; deterministic output; repository-relative paths only; never the holdout or its backup;
recorded LLM data only as I-intermediates
**Scale/Scope**: under 5,000 records and 2,000 files (the recorded corpus as it is)

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; the Python oracle run is recorded evidence, not tooling |
| II Offline, deterministic core | pass: no network, clock or random draw; the module is Qt-free; git queries are local, read-only, fixed argv |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | n/a: no MIDI written |
| V Test-first, evidence | pass: four named CTests plus the governance check with a planted second reader |
| VI Honest quality claims | pass: known differences (defaults relative to `--root`, attributes check-only) listed |
| VII Provenance, privacy | pass: no reply, prompt or plan text copied; canary guard refuses; holdout never opened |

Post-design re-check: unchanged (pass). The one declared process launch (git, read-only) is recorded under Complexity
Tracking.

## Project Structure

### Documentation (this feature)

```text
specs/913-mg-913-studio-corpus-census-and-read/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/corpus-cli.md
├── equivalence.md        # oracle script, inputs by class, per-field verdicts, path-map row proposals
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/corpus.h     # loader, census, records, attributes, taxonomy, holdout verify
src/analysis/corpus.cpp                   # source list, six readers, duplicates, census
src/analysis/corpus_attributes.cpp        # rule r6-attr-1 sidecars and their check
src/analysis/corpus_taxonomy.cpp          # MG-739 taxonomy, redaction guard, markdown
src/analysis/corpus_holdout.cpp           # MG-776 seal record verification (GitQuery interface)
src/cli/studio_corpus.cpp                 # five handlers and catalog rows
src/cli/studio_core.h, studio_commands.cpp  # one declaration and one registration line
tests/r7/corpus/corpus_check.cpp          # core.r7_corpus, core.r7_corpus_taxonomy
tests/r7/corpus/corpus_cli.cmake          # cli.r7_corpus, cli.r7_corpus_holdout_verify
tests/governance/r7/corpus_single_reader_test.cmake  # governance.r7_corpus_single_reader
tests/fixtures/r7/corpus/                 # planted roots and expected oracle outputs
docs/lab/reference/cli/command-catalog.md, studio action audit, scripts/experiments/studio.py api block (generated)
```

**Structure Decision**: one core module split in four files by concern (G6 owns src/analysis/corpus*), one studio file
for the group; the registration touches studio_core.h and studio_commands.cpp with one line each.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| read-only git queries in holdout-verify | the verdicts `unseal_not_committed` and `unseal_not_after_freeze` depend on the commit that added unseal.json | reading .git objects directly is far larger and fragile; taking the facts as options lets a caller assert them |
