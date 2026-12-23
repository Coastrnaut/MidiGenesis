# Tasks: Export reproducibility and fidelity guards (MG-2113)

**Input**: specs/2113-mg-2113-exported-midi-or-package-system-guard/ (plan.md, spec.md, research.md, data-model.md, contracts/)

Five parts, each its own proposed id and phase (MG-2113a = US1, b = US2, c = US3, d = US4, e = US5); each part is built, tested and
gated on its own. Feature CTest regex for the whole item: `^backlog\.cap_0498\.ac0[1-5]_`.

| Part | Feature regex | Touched areas | Planted fault |
|---|---|---|---|
| a | `^backlog\.cap_0498\.ac01_smf_hash_cross_platform_golden$` | `^backlog\.cap_0504\.ac02_` | `one-byte-hash` |
| b | `^backlog\.cap_0498\.ac02_musicxml_measure_duration_check$` | `^core\..*musicxml\|^core\.production\|^mcp\.` | `first-time-only` |
| c | `^backlog\.cap_0498\.ac03_hold_note_across_section_boundary$` | `^core\.mgl\|^mgl\.\|^cli\.mgl\|^docs\.mgl` | `cut-at-boundary` |
| d | `^backlog\.cap_0498\.ac04_deterministic_export_no_wall_clock$` | `^backlog\.mg3524\.\|^core\.r6_studio_(export_manifest\|album)$\|^ws\.archive\|^core\.workspace_archive\|^cli\.ws_` | `wall-clock-planted` |
| e | `^backlog\.cap_0498\.ac05_bundle_listing_identical$` (name to be confirmed) | `^core\.production\|^core\.bundle\|^cli\.export` | `extra-file` |

Every part also runs `ctest --preset agent-ninja-product` (CMake files change).

## Phase 1: Setup

- [ ] T001 Ask the lead to allocate MG-2113a..e (one AC each) and to confirm the AC-5 test name; until then the parts are worked under MG-2113 in this folder

## Phase 2: Foundational

- [ ] T002 Before any product edit (parts c and d), on main: record the SMF sha256 of the part-c fixture without the statement, and note in the test that the other studio formats already export byte-identically (part d's baseline)

## Phase 3: US1 / MG-2113a - The same file on every system (P1)

- [ ] T003 [US1] Write tests/core_standalone/export_hash_table_check.cpp after tests/core_standalone/note_table_check.cpp: rows "route<TAB>input<TAB>seed<TAB>bytes<TAB>sha256" for generate (composeSong + writeSmf V3), production full-song file (exportProductionMidi) and studio `export --format mid` in process, two presets (first two by id, the second with `meterNumerator = 3`) x seeds 1 and 2; `--write TABLE REASON` never replaces an existing file; planted `one-byte-hash` on a table copy must fail naming the row; print `export_hash_table_check: OK`
- [ ] T004 [US1] Write tests/fixtures/portable_math/export_hash_v1.tsv with `--write` on Windows; register `backlog.cap_0498.ac01_smf_hash_cross_platform_golden` in tests/core/CMakeLists.txt next to note_table_check (link mg_studio_cli mg_core, mg_apply_flags, PASS_REGULAR_EXPRESSION `export_hash_table_check: OK`, TIMEOUT 300); the Linux and macOS CI jobs run it unchanged

## Phase 4: US2 / MG-2113b - Measures that add up (P2)

- [ ] T005 [US2] src/export/package.cpp `checkMusicXmlStructure` (~724): per part track `<divisions>` and the `<time>` in force; per measure a cursor (note without `<chord/>`/`<grace/>` adds `<duration>`, `<forward>` adds, `<backup>` subtracts), keep the maximum; at `</measure>` without `implicit="yes"`, when a time is in force and max != beats*4*divisions/beat-type, add "part <id> measure <n>: length <x> divisions, <b>/<t> needs <y>"
- [ ] T006 [US2] Write tests/core_standalone/musicxml_measure_check.cpp: hand-written 4/4 -> 3/4 score with measure 5 of four beats (exactly 1 finding naming measure 5 and 3/4), an implicit pickup (0), toMusicXml of the songs of musicxml_fidelity_check.cpp (0); planted `first-time-only` (time in force pinned to the first) must report the after-change measures; register `backlog.cap_0498.ac02_musicxml_measure_duration_check` in tests/generators/CMakeLists.txt
- [ ] T007 [US2] Run every existing test that asserts `checkMusicXmlStructure(...).empty()` (ai_provenance_mark, musicxml_chord_symbols, musicxml_dynamics, musicxml_fidelity, musicxml_percussion, musicxml_voices checks); any new finding there is an exporter bug: fix it in toMusicXml within this part when it is a measure-filling fix of under an hour, otherwise stop and report it to the lead as a new item; the check is never relaxed

## Phase 5: US3 / MG-2113c - Held notes stay held (P2)

- [ ] T008 [US3] include/midigenesis/mgl/ast.h `Document`: `bool holdAcrossSections = false;  // MG-2113c HOLD ACROSS SECTIONS`; src/mgl/parser.cpp (~361) parse `HOLD ACROSS SECTIONS` (second one refused as a second ARRANGE ENERGY is); src/mgl/ast_json.cpp read (~418) and write (~801) `"hold": "across_sections"` (absent = false); src/mgl/format.cpp (~39) line; src/mgl/direction_effects.cpp (~48) effect `hold_across_sections`
- [ ] T009 [US3] src/mgl/compiler.cpp (~774): with the flag, a note starting in its section and ending after s1 keeps its length and counts as held; after all cells, trim each held note per track to the next onset of the same pitch and to the song end; note `mgl.compile.held` beside `mgl.compile.clipped` (~1085); register the code in src/mgl/diagnostic_registry.cpp
- [ ] T010 [US3] Document the statement in the MGL reference (docs/guides, the file that lists ARRANGE ENERGY) and regenerate any generated diagnostic list
- [ ] T011 [US3] Write tests/core_standalone/mgl_hold_across_check.cpp: two sections, a pad engine crossing the boundary; with the statement clipped count lower and the held note's length equal to the engine's; without it, SMF sha256 equals the T002 value; parse/format/JSON round trip; planted `cut-at-boundary` must fail; register `backlog.cap_0498.ac03_hold_note_across_section_boundary` in tests/core/CMakeLists.txt

## Phase 6: US4 / MG-2113d - Exports that do not depend on the clock (P1)

- [ ] T012 [US4] include/midigenesis/workspace/archive.h `ArchiveRequest`: `bool reproducible = false;` ("default false (workspace command); studio true"); src/workspace/archive.cpp (~342-392): with it, `now` = newest RevisionRecord::createdAt in the workspace (identity createdAt when none), backup name and `archiveId` = "archive-" + first 16 hex of sha256 of the sorted source list; staging and partial names unchanged
- [ ] T013 [US4] src/cli/studio/studio_album_export.cpp: set `request.reproducible = true` (~446) and `manifest["reproducible"] = true` for every format (~471); update the export manifest schema text if it describes the field
- [ ] T014 [US4] Write tests/cli/studio/export/export_determinism_check.cpp: from two copies of one workspace folder, every studio format exported once from each into two folders with Host clocks a day apart and different id seeds; all files byte-identical; the archive opens and imports; planted `wall-clock-planted` must fail naming the file; register `backlog.cap_0498.ac04_deterministic_export_no_wall_clock` in tests/core/CMakeLists.txt next to export_take_check (link mg_studio_cli mg_core, RUN_SERIAL)

## Phase 7: US5 / MG-2113e - Whole bundles that compare (P2)

- [ ] T015 [US5] include/midigenesis/export/package.h + src/export/package.cpp: `BundleListing` (files sorted by relative path with forward slashes, byte order; leftOut with reasons, empty today), `listBundle(dir)`, `compareListings(a, b)` lines "<path>: differs|only in first|only in second|left out (<reason>)"
- [ ] T016 [US5] Write tests/core_standalone/bundle_listing_check.cpp: exportBundle twice with renderAudio on (built-in renderer) into the test temp folder; listings equal with at least one .wav; planted `extra-file` named; register `backlog.cap_0498.ac05_bundle_listing_identical` in tests/generators/CMakeLists.txt with its own TEMP as core.production_midi does

## Phase 8: Polish

- [ ] T017 Per part: run its feature regex, touched-area regex and `agent-ninja-product` through the test token; report that no existing golden changed (part d changes only studio archive bytes, which no golden holds)

## Dependencies

T001 first. T002 before T008-T013. Parts are otherwise independent: US1, US2, US3, US4 and US5 can run in parallel on disjoint files
(US2 and US5 both touch src/export/package.cpp, so run them one after the other or in one slot).

## Parallel examples

US1 with US3 with US4; US2 then US5.

## Implementation strategy

MVP: US1 (MG-2113a) and US4 (MG-2113d), the P1 parts. Then US2, US3, US5. Each part about 1.5-2.5 h.
