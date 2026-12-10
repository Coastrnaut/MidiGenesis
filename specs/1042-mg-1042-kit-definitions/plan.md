# Implementation Plan: Typed kit experiment definitions (MG-1042)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1042-mg-1042-kit-definitions/spec.md`

## Summary

Add the first slice of the native experiment kit (F46 KIT-01) to `mg_evidence`: a strict reader for
`mg.kit.definition/1` and four commands, `kit validate`, `kit migrate`, `kit map` and `kit scaffold`. Definitions are
data files outside docs; operation ids and brief sets resolve only through two explicit catalog files. Other
versions are refused; the one older form (a legacy registry entry) is turned into a draft only by `kit migrate` with
a per-field disposition list; `kit map` records a successor with an explicit difference list and no equivalence
claim unless research signs. Pipelined: this plan stops at analyze; implementation waits for MG-1022 (docs-literal
scan), MG-1023 (error convention), MG-1024 (JSON precision and UTF-8) and MG-1032 (simple-id check).

## Technical Context

**Language/Version**: C++20, standard library only (tools/evidence rule).

**Primary Dependencies**: mg_evidence_lib (command table, `parseJson`, `dumps`, `sha256`, `readBytes`,
`atomicWrite`); MG-1023 error helpers, MG-1024 exact-int JSON access and `isValidUtf8`, MG-1032 simple-id check.
The kit does not link mg_core generator code (definitions only).

**Storage**: files: definition JSON, operation catalog, brief-set catalog, legacy registry (read-only), differences
file, successor record, migration draft, optional open trace.

**Testing**: CTest `cmake -P` drivers under `tests/evidence/kit/` calling the built `mg_evidence` on planted
fixtures (labels `evidence`), plus a planted-literal case for the MG-1022 docs-literal check.

**Target Platform**: Windows x64 (record), Linux and macOS (development); canonical output byte-identical.

**Project Type**: CLI tool commands (repository research tooling, never installed).

**Performance Goals**: none claimed; inputs bounded (FR-016).

**Constraints**: Qt-free and network-free (link guard, `governance.r7_evidence_no_qt`); no process start; no file
under `docs/` opened; registry and results read-only; dev fixtures only; never `out/` or the holdout.

**Scale/Scope**: about 900 lines of C++ in 4 new files under `tools/evidence/kit/`, one-block registrations (S9),
one schema document in `resources/kit/`, one MANIFEST row, about 30 fixture files.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | existing presets; standard C++; no platform `#ifdef` | pass |
| II Offline, deterministic | no network, no process; canonical sorted-key output; no clock in outputs | pass |
| III Modular, safe | tooling in mg_evidence, not mg_core or the product; no download; safe ids, no free paths | pass |
| IV MIDI correctness | no MIDI handled in this slice | n/a |
| V Test-first evidence | every FR/SC maps to a planted CTest case; goldens are hand-written expectations | pass |
| VI Honest quality | equivalence never claimed by default; drafts refused until resolved | pass |
| VII Privacy | definitions hold no credentials; budget is a request, never an authorization | pass |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/1042-mg-1042-kit-definitions/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/kit/                   (new; G10 owns the folder; MG-1043..1046 add subfolders)
├── kit.h                             definition types, catalog types, error codes
├── definition.cpp                    strict reader, canonical form, bounds
├── migrate.cpp                       kit migrate and kit map (legacy entry, successor record)
└── kit_commands.cpp                  validate, migrate, map, scaffold; --trace-opens
tools/evidence/CMakeLists.txt         +4 sources (S9: one block)
tools/evidence/commands.h/.cpp        +1 line each (kitCommands())
resources/kit/definition-1.schema.json  (JSON Schema document; MANIFEST row, mode data)
resources/MANIFEST.json               +1 row
tests/evidence/kit/                   kit.cmake driver, definitions/, catalogs/, legacy/, goldens/
tests/evidence/CMakeLists.txt         +1 block (evidence.r8_kit_def_*)
MG-1022 docs-literal check list       + tools/evidence/kit/ (one line, after MG-1022 lands)
tests/fixtures/pins-manifest.json     + rule for tests/evidence/kit/legacy/** (planted entry_sha256 literals)
```

**Structure Decision**: a new `tools/evidence/kit/` folder keeps the kit disjoint from the RC1 runner files
(run.cpp, runall.cpp, runner_checks.cpp, freeze.cpp, build_record.cpp stay unchanged until X06). S9 write order:
MG-1023 → 1027 → 1022 → 1019 → 1017 → 1042; MG-1110 wrote its block earlier on this branch (divergence note in the
MG-1110 plan); MG-1042 appends after it.

## Test plan (CTest names)

| Test | Covers |
|---|---|
| `evidence.r8_kit_def_valid` | FR-001, FR-007, SC-001 (two runs byte-identical), SC-002 (second data-only definition) |
| `evidence.r8_kit_def_invalid` | FR-002..FR-006, FR-015, FR-016, edge cases; 14 planted invalid files with code + path |
| `evidence.r8_kit_def_version` | FR-008, SC-003 (`/0`, `/2`, missing; type mismatch not coerced) |
| `evidence.r8_kit_def_migrate` | FR-009, FR-013, SC-003, SC-005 (draft golden, draft refused, registry unchanged) |
| `evidence.r8_kit_def_map` | FR-012, FR-013, SC-005 (successor golden, unsigned equivalence refused, empty differences) |
| `evidence.r8_kit_def_nodocs` | FR-010, FR-010a, FR-011, SC-004 (open trace, path ids, planted literal) |
| `evidence.r8_kit_def_scaffold` | FR-014, SC-006 |

## Complexity Tracking

None.
