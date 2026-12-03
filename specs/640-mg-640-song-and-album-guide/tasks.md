# Tasks: Song and album guide (MG-640)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/guide-check.md, quickstart.md
**Tests**: required (Round 5 test-first rule): checker red phase before the guide; self-test per defect class.

## Phase 1: Setup

- [X] T001 Configure and build Release in the slot (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`); log to .autonomy/evidence/MG-640/build-release.log
- [X] T002 Capture the live catalogues used by the guide (usage texts of midigenesis, mgl, judge, listen, midigenesis_ws, album, both MCP servers' --help; MCP tools/list; metric registry; presets) into .autonomy/evidence/MG-640/catalogues.txt for authoring reference

## Phase 2: Foundational (checker)

- [X] T003 Write scripts/song_album_guide_check.py catalogue collection (usage parsing into tool -> sub-command -> options, MCP tools/list over stdio for midigenesis_mcp and midigenesis_ws_mcp on a temp workspace, metric_tool write-docs registry ids, `midigenesis presets` ids); missing tool or unreadable catalogue -> exit 2
- [X] T004 Add guide parsing in scripts/song_album_guide_check.py: code spans and `$ ` lines; classes UNKNOWN-COMMAND, UNKNOWN-OPTION, UNKNOWN-TOOL, UNKNOWN-METRIC, UNKNOWN-PRESET; steps under `## One song` / `## An album` -> STEP-NO-COMMAND
- [X] T005 Add POLICY-MISSING (research R5 phrases), QUALITY-CLAIM (research R4 denylist), PENDING-OUTSIDE (MG-633, MG-636, MG-637, MG-638, MG-641, MG-642 only under `## Not yet available`), GENERATED-STALE / GENERATED-MISSING with `--write` (refused while other defects exist) in scripts/song_album_guide_check.py
- [X] T006 Add `--self-test` in scripts/song_album_guide_check.py: clean copy has 0 defects; one seeded mutation per defect class is detected; summary `song album guide selftest: all N defects detected`
- [X] T007 Register CTest docs.song_album_guide_mg640 and docs.song_album_guide_negative in tests/round5_song_album_guide.cmake (only if midigenesis_ws and midigenesis_ws_mcp targets exist; Qt PATH/QT_PLUGIN_PATH environment as docs.check) and include it from tests/CMakeLists.txt (one line); re-run `cmake --preset windows-msvc`
- [X] T008 Red phase: run the checker before the guide exists (exit 2/1 expected) and log to .autonomy/evidence/MG-640/red-phase.log

## Phase 3: User Story 1 - one full song (P1) MVP

**Independent test**: every step under `## One song` names a verified command or tool.

- [X] T009 [US1] Write docs/guides/song-and-album.md sections: purpose, before you start, who does what, `## One song` with steps S0, S1 plan with hook, S1.5 lint, S3 compile, S4 measure, S5 critique, S6 revise, S7 select, S8 export; each names commands/tools/metrics from the live catalogues and its failure path (FR-015)
- [X] T010 [US1] Add `mg-verify` blocks for offline steps that run on the examples (validate --lint, compile) in docs/guides/song-and-album.md, executed by docs.check

## Phase 4: User Story 2 - album (P2)

- [X] T011 [US2] Write `## An album` steps (bible, add tracks, sequence, check, metrics, listening, export) in docs/guides/song-and-album.md using `midigenesis_ws album` sub-commands and flags from the live usage

## Phase 5: User Story 3 - spend, consent, listening rules (P2)

- [X] T012 [US3] Write the rules section and budget estimates (labelled estimates; MG-642 blocked on an owner cap) with the human-control invariants (FR-013) and keyboard route via the quickstart (FR-014) in docs/guides/song-and-album.md

## Phase 6: User Story 4 - Claude Code over MCP (P3)

- [X] T013 [US4] Write `## Claude Code over MCP` naming the MCP tools of both servers and the grants in docs/guides/song-and-album.md

## Phase 7: User Story 5 - not yet available (P3)

- [X] T014 [US5] Write `## Not yet available` listing MG-633, MG-636, MG-637, MG-638, MG-641, MG-642 in docs/guides/song-and-album.md

## Phase 8: Polish and verification

- [X] T015 Generate the reference block with `--write`, then run the checker (green) and self-test; logs .autonomy/evidence/MG-640/green-check.log and selftest.log
- [X] T016 Link the chapter from docs/guides/quickstart.md "Next steps" (one line) and run docs_check.py over the slot; log .autonomy/evidence/MG-640/docs-check.log
- [X] T017 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` -j 16; log .autonomy/evidence/MG-640/ctest-governance-docs.log
- [X] T018 Write .autonomy/evidence/MG-640/notes.md (source revision, commands, results, limitations, divergence from MG-639) and commit scoped changes

## Requirement to test map

| Requirement | Test |
|---|---|
| FR-001, FR-002, SC-001 | docs.song_album_guide_mg640 (STEP-NO-COMMAND) |
| FR-003 | UNKNOWN-COMMAND / UNKNOWN-OPTION; negative self-test |
| FR-004 | UNKNOWN-TOOL |
| FR-005 | UNKNOWN-METRIC / UNKNOWN-PRESET |
| FR-006 | GENERATED-STALE / GENERATED-MISSING |
| FR-007, FR-013, FR-015 | POLICY-MISSING |
| FR-008, SC-005 | QUALITY-CLAIM |
| FR-009 | PENDING-OUTSIDE |
| FR-010, SC-003 | docs.song_album_guide_negative |
| FR-011, SC-004 | docs.check, governance/docs suite |
| FR-012, FR-014 | reviewer reading (checklist CHK008, CHK019) |

## Optional real validation (not in this feature)

- Running the AI stages against real Claude or Qwen is MG-642, blocked until the owner sets a spend cap.
- Owner reading of the chapter for usability is human-only and not claimed.

## Dependencies

Phase 1 -> Phase 2 -> US1 -> (US2, US3, US4, US5 in any order; same file, so sequential) -> Phase 8.
Parallel: T003-T006 are one file (sequential); T007 [different file] may run alongside T004-T006.

## Phase 9: Convergence

- [X] T019 Record in specs/640-mg-640-song-and-album-guide/contracts/guide-check.md that an option absent from a usage text is accepted only when an mg-verify block of the guide runs it (docs.check executes it), as for `mgl validate --lint`, per FR-003 (partial)
