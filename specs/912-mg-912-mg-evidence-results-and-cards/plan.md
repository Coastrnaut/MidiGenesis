# Implementation Plan: `mg_evidence results write/check` and `cards fold/check` (MG-912)

**Branch**: `feat/mg-910-912-evidence-pack` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/912-mg-912-mg-evidence-results-and-cards/spec.md`

## Summary

MG-912 is implemented first in the group because MG-911 reads its registry build. It adds the shared freeze.py port
`entries.h` (entries in experiments-file order with fields, weight, family, moves, support rule, text hash; rules hash;
frozen.json) and the results registry (`results.h`: `resultsBuild`, registry.json in Python `json.dumps(indent=2,
sort_keys=True, ensure_ascii=False)` form, registry.md, check). The cards fold (`cards.h`) ports `fold_e41`,
`fold_e43`, `fold_e44` (over MG-901 `clustersAt`), `validity_fold`, the summary page, `validity_check` and
`validity_summary_check`; the shipped renderer runs as `<studio> studio metrics card --all ... --json` through G1's
process helper with QT_QPA_PLATFORM=offscreen inherited from mg_evidence's environment.

## Technical Context

**Language/Version**: C++20 (MSVC presets; portable standard C++); CMake 3.25 script mode for tests
**Primary Dependencies**: G1 mg_evidence_lib (cli, canonjson, files, experiments, proc); mg_core
(`mg::analysis::clustersAt`, `mg::platform::setEnv`, `mg::Json`, sha256)
**Storage**: files under `--root`
**Testing**: CTest `evidence.r7_results` (no studio) and `evidence.r7_cards` (needs `midigenesis_ws`, offscreen)
**Target Platform**: Windows x64 primary; portable
**Project Type**: repository tooling CLI
**Performance Goals**: results under 1 s; cards bounded by two renderer calls (a few seconds)
**Constraints**: no Qt linked, no network; only the `--studio` program is started (FR-008)
**Scale/Scope**: about 1100 lines C++, 400 lines CMake tests, 150 lines oracle, 4 schema files

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++20/CMake; Python only as the oracle of the code it replaces |
| II Offline, deterministic | pass: no network; the renderer is the local studio program |
| III Modular, safe integrations | pass: pack files; renderer through the allowlisted launch helper; clusters from mg_core |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: two named CTests on planted roots, byte comparison |
| VI Honest quality | pass: null, contrary and not-estimable results listed like supporting ones (unchanged texts) |
| VII Provenance, license | pass: MIT unchanged |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/912-mg-912-mg-evidence-results-and-cards/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/results-cards-cli.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/
├── entries.h / entries.cpp        # freeze.load, rules_sha256, read_frozen (shared with MG-911)
├── pyfmt.h / pyfmt.cpp            # _cell, Python str() of values, round(x, 6) (shared with MG-911)
├── results.h / results.cpp        # results_build, results_md, dump, write, check
├── results_commands.cpp           # results write|check
├── cards.h / cards.cpp            # card_render, support, fold_e41/e43/e44, validity_fold, summary, checks
├── cards_commands.cpp             # cards fold|check [--summary-only]
├── commands.h / commands.cpp      # + resultsCommands(), cardsCommands()
└── CMakeLists.txt                 # + sources
docs/cli/schema/evidence-results-write.schema.json, evidence-results-check.schema.json,
                evidence-cards-fold.schema.json, evidence-cards-check.schema.json
tests/evidence/results/results.cmake, results/oracle.py
tests/evidence/cards/cards.cmake, cards/oracle.py
```

**Structure Decision**: as MG-911; results is a library routine first and a command second (FR-003).

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Sets QT_QPA_PLATFORM in its own environment | the launch helper takes no environment argument | a new launch site would need a new allowlist entry |
| No renderer timeout | the launch helper has none (Python: 600 s) | bounded by the CTest timeout; stated in Clarifications |
