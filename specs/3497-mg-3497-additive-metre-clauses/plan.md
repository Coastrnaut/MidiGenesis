# Implementation Plan: MG-3497 7/8 groupings by role, hat density apart, hats rewritten alone

**Branch**: `feat/r7-g056-evaluation` | **Date**: 2026-12-12 (structure completed 2026-12-21) | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3497-mg-3497-additive-metre-clauses/spec.md`

## Summary

Core (Qt-free): `include/midigenesis/generators/rhythm_guide.h`, `src/generators/textures/rhythm_guide.cpp`
(hatsPerUnit, countAdditiveHits, rewriteAdditiveHats, compareAdditiveGroupings). CLI `additive-compare` in
`src/cli/main.cpp`, README row. Order sites: two `std::sort` rows in `tests/core_standalone/order_sites.tsv`.
Tests: `tests/core_standalone/additive_groupings_check.cpp` (parts roles, counts, hats), `tests/cli/additive_compare.cmake`.
Second read (lead 2026-12-12 23:48): song-from-source plan keys `additive_groups`/`hats_per_unit`, MCP `rhythm.drums`
`additive_groups`/`hats_per_unit`, `additive-compare --out FOLDER`. This pass runs the tests (T007); no code change is
planned unless a test fails.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core generators (Qt-free), midigenesis CLI, MCP rhythm tools, QtTest for `test_mcp_rhythm`

**Storage**: MIDI files written by `--out`

**Testing**: CTest `generators.additive_groupings_by_role`, `generators.additive_counts_from_notes`,
`generators.additive_hats_rewrite_keeps_kicks`, `cli.additive_compare`, `cli.song_from_source`, `test_mcp_rhythm`

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: each test under its 300 s timeout

**Constraints**: hatsPerUnit 1 gives the MG-1065 pattern unchanged; one rng call per statement

**Scale/Scope**: existing implementation; verification only

## Constitution Check

- I Native toolchains: Ninja agent preset; mg_core stays Qt-free. PASS
- II Local-first, deterministic: offline, seeded. PASS
- III Modular engines: additive pattern stays in rhythm_guide. PASS
- IV MIDI correctness: counts read from the written notes; locked hats kept. PASS
- V Proportionate verification: core, CLI and MCP tests. PASS
- VI Honest quality: the command reports disagreements instead of hiding them. PASS
- VII Provenance/licence: original patterns. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3497-mg-3497-additive-metre-clauses/
├── plan.md
├── research.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/rhythm_guide.h
src/generators/textures/rhythm_guide.cpp
src/cli/main.cpp, docs/cli/README.md
tests/core_standalone/additive_groupings_check.cpp, tests/core_standalone/order_sites.tsv
tests/cli/cli/additive_compare.cmake
tests/unit/test_mcp_rhythm.cpp
```

**Structure Decision**: unchanged from 2026-12-12.

## Complexity Tracking

None.
