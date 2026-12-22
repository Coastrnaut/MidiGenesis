# Tasks: Song and album guide, reading which section failed (MG-2608)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/guide-adherence-sections.md
**Tests**: requested (backlog.r8_335.ac01).

## Phase 1: Setup

- [X] T001 Create tests/docs/song_album_sections/song_album_sections.cmake (cmake_minimum_required 3.25; inputs CLI, GUIDE, WORK; prints `song_album_sections: OK`)

## Phase 2: Foundational

- [X] T002 In the script: generate a song with `midigenesis generate --preset pop --seed 3`, write the brief `{"sections": [{"bars": 97}], "excluded_roles": ["bass"]}` and run `midigenesis adherence song.mid --brief brief.json`

## Phase 3: User Story 1 - Find the section that failed (P1)

- [X] T003 [US1] Add the marked paragraph (between `<!-- mg2608:start -->` and `<!-- mg2608:end -->`) to "S4 Measure" in the MG-640 part of docs/guides/ai-composer.md: structure items, satisfied false, region with section_index, section, start_bar and end_bar (from 0, end bar not included), -1 for the whole song, asks with status not_met and hard_violations as the whole-song view; no dotted names
- [X] T004 [US1] In the script: read the MG-640 part of the guide, require the marked paragraph and every field name in it to occur in the real report; follow the reading on the report: a failed structure item with section_index 0, its section label, start_bar 0 and an end_bar above it, and a failed item with section_index -1; the asks list has not_met at least 2 and the report's hard_violations is at least 2
- [X] T005 [US1] In the script: planted guide = the guide with the marked lines removed; the same guide check must fail on it

## Phase 4: User Story 2 - Role statements (P2)

- [X] T006 [US2] In the script: the four role statements of the contract occur in the MG-640 part (real guide)

## Phase 5: Polish

- [X] T007 Register backlog.r8_335.ac01 in tests/song_album_guide.cmake (needs only `midigenesis`) with PASS_REGULAR_EXPRESSION `song_album_sections: OK` and TIMEOUT 300; add the core-step dropped row if the gate core filter drops it
- [X] T008 Build midigenesis, mg_repo_check, midigenesis_ws, the MCP servers and mg_core_tests through the token; run backlog.r8_335.ac01, docs.song_album_guide_mg640, docs.song_album_guide_negative and governance.r6_test_honesty

## Dependencies

T001 -> T002 -> T004 -> T005; T003 before T004; T006 after T001; T007, T008 last.
