# Tasks: Arpeggio without a chord follows the key's mode (MG-3487)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/sound-rules.md](contracts/sound-rules.md)

## Phase 1: Setup

- [X] T001 Register `arp_minor_third_check` (CTest `backlog.mg_3487.ac01_arpeggio_minor_third`) in tests/generators/CMakeLists.txt and `mg3487_stored_arp` (CTest `backlog.mg_3487.ac01_stored_song_replay`) in tests/cli/CMakeLists.txt
- [X] T002 [P] Dropped-list rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T003 Context switch for the old third and `arpFallbackThird` in include/midigenesis/generators/generators.h and src/generators/rhythm_arrangement.cpp

## Phase 3: User Story 1 - A minor-key arpeggio without chords sounds minor (P1)

**Independent test**: eight patterns in A minor give only A, C, E; in C major the notes equal the old rule's.

- [X] T004 [US1] Use the third in `generateArpeggio` in src/generators/rhythm_arrangement.cpp; version 2 for `arp_*` in src/generators/catalog.cpp
- [X] T005 [US1] Checks of FR-001, FR-002, FR-004 in tests/core_standalone/arp_minor_third_check.cpp

## Phase 4: User Story 2 - A song saved earlier keeps its notes (P1)

**Independent test**: a stored song without the mark replays with 0 different notes.

- [X] T006 [US2] Compile option, mark `mgl.sound_rules` and note `mgl.compile.sound_rules` in include/midigenesis/mgl/compiler.h, src/mgl/compiler.cpp, src/mgl/diagnostic_registry.cpp and src/mgl/diagnostic_census.cpp
- [X] T007 [US2] Replay option in include/midigenesis/mgl/replay.h and src/mgl/replay.cpp; mark, second try, result field and warning in src/cli/studio/studio_reproduce.cpp
- [X] T008 [US2] `--sound-rules 1|2` in src/cli/mgl_cli.cpp
- [X] T009 [US2] Checks of FR-005..FR-008 in tests/core_standalone/arp_minor_third_check.cpp and tests/cli/studio/reproduce/test_mg3487_stored_arp.cpp

## Phase 5: Polish

- [X] T010 Regenerate the catalogue fixtures and generated references; list every changed golden below (FR-003)
- [ ] T011 Run the feature tests, the catalogue, benchmark, MGL and reproduce suites, `governance.interface_index` and `governance.r6_test_honesty`; confirm with git that no file of FR-009 changed

## Dependencies

T003 before US1; US1 before US2; T010 and T011 last. T002 can run beside T001.

## Implementation strategy

MVP is US1 with US2 (the lead's condition ships with the change).

## Changed goldens (FR-003)

No fingerprint and no recorded note changed: the catalogue fixture context has chords. Reason for every row: the `arp_*`
strategies are version 2 (MG-3487), unless the row says otherwise.

| File | Old | New |
|---|---|---|
| tests/catalog/fixtures.json, tests/catalog/metadata.json, strategies.md | version 1 | version 2 for arp_up, arp_down, arp_updown, arp_downup, arp_converge, arp_diverge, arp_random, arp_evolving |
| tests/unit/strategy_test_support.h | expected version 1 | expected version 2 for `arp_*` |
| tests/fixtures/lab/cycles/c05_arpeggio_register/report.json, report.md; tests/fixtures/lab/promoted.json | `"version": 1`, `(v1)` | `"version": 2`, `(v2)`; every score, seed and fingerprint is the same |
| resources/mgl/diagnostics.json | before this change | one code more, sha256 9f9b4a11... after merging batch D (new code `mgl.compile.sound_rules`); resources/MANIFEST.json holds the new hash |
| tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md | 3875 seed variants | 3900 seed variants (25 for the new code) |
| tests/governance interface-index.json | 364 schemas | 365 schemas (`mg.album.stage/1`, MG-1161) |
| strategies.md, tests/catalog/metadata.json: `ra_reversible_palindrome` | "into an exact retrograde" | "so the same bars return in reverse order" (text correction asked by the lead; no output change) |

tests/r6/mgl/versions/version_checks.h compiles the recorded version corpus under sound rules 1; its manifest is unchanged.
