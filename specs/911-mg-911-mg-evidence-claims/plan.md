# Implementation Plan: `mg_evidence claims holm/table` and `tables render/drift` (MG-911)

**Branch**: `feat/mg-910-912-evidence-pack` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/911-mg-911-mg-evidence-claims/spec.md`

## Summary

Four commands on G1's `mg_evidence`: `claims holm` and `claims table` (family and claim tables over the MG-902 Holm,
the frozen-rules refusal, inventory parsing and the R2 status rules), `tables render` (table specs, rows from the
results registry and the family table, half-even rendering, marked fragments and numbers.md) and `tables drift` (the
manuscript scan). They read the experiments file through a shared freeze.py port (`entries.h`: entries in file order
with fields, weight, family, moves, support rule and text hash; rules hash; frozen.json) and the results registry
build of MG-912 (`results.h`), both in this branch. Nothing here writes the multiplicity registry or any frozen text.

## Technical Context

**Language/Version**: C++20 (MSVC presets; portable standard C++); CMake 3.25 script mode for tests
**Primary Dependencies**: G1 mg_evidence_lib (cli, canonjson, files, experiments); MG-912 results build (same
branch); mg_core `mg::analysis::holm` (MG-902), `mg::Json`, sha256
**Storage**: files under `--root` / `--out` only
**Testing**: CTest `evidence.r7_claims`, `evidence.r7_tables` (cmake -P; oracle.py beside each)
**Target Platform**: Windows x64 primary; portable
**Project Type**: repository tooling CLI
**Performance Goals**: each command under 1 s on a 70-entry experiments file
**Constraints**: no Qt, no network, no process start; read-only frozen inputs (FR-005)
**Scale/Scope**: about 1000 lines C++, 350 lines CMake tests, 150 lines oracle, 4 schema files

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++20 and CMake; Python only as the oracle of the code it replaces |
| II Offline, deterministic | pass: no network, no clock; byte-identical outputs |
| III Modular, safe integrations | pass: pack files on G1's library; Holm from mg_core, no second copy |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: two named CTests with planted roots and byte comparison; read-only hashes before/after |
| VI Honest quality | pass: not_run members named with p = 1; no claim is computed beyond the frozen rules |
| VII Provenance, license | pass: MIT unchanged |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/911-mg-911-mg-evidence-claims/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/claims-tables-cli.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/
├── entries.h / entries.cpp          # from MG-912 (T005): freeze.load, rules_sha256, read_frozen, _list
├── pyfmt.h / pyfmt.cpp              # from MG-912 (T006), extended here: %.6g, Decimal(repr) half-even, render_value
├── claims.h / claims.cpp            # family_table, inventory_reasons, status_after, claim_table, claim_table_md
├── claims_commands.cpp              # claims holm|table
├── tables.h / tables.cpp            # table_specs, table_rows, fragments, numbers, drift
├── tables_commands.cpp              # tables render|drift
├── commands.h / commands.cpp        # + claimsCommands(), tablesCommands()
└── CMakeLists.txt                   # + sources
docs/cli/schema/evidence-claims-holm.schema.json, evidence-claims-table.schema.json,
                evidence-tables-render.schema.json, evidence-tables-drift.schema.json
tests/evidence/claims/claims.cmake, claims/oracle.py
tests/evidence/tables/tables.cmake, tables/oracle.py
```

**Structure Decision**: shared parsing (entries, Python number formatting) in their own pack files so MG-912 and later
groups reuse them; command files stay thin.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Hand regex replacements for inventory and drift patterns | std::regex lacks lookbehind (`(?<!\\)\|`, `(?<![\w.\-])`) and lazy `.*?` semantics differ | ECMAScript regex cannot express the lookbehinds |
