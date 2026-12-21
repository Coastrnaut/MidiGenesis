# Tasks: Anchor notes in an MGL track section (MG-3812)

**Input**: Design documents from `specs/3812-mg-3812-mgl-melody-anchor-notes/`

**Tests**: requested by the ledger acceptance; each story writes its test first.

## Phase 1: Setup

- [x] T001 [P] Write the plan tests/fixtures/mgl/mg3812/anchors.mgl: a lead with an engine, three anchors in one section (one between beats, one with a velocity), TENSION, ENERGY and CADENCE in that section, DENSITY and VARIATION on the track

## Phase 2: Foundational

- [x] T002 Add `anchors` to `SectionOverride` in include/midigenesis/mgl/ast.h ("pitch, a note name"; "bar 1 is the first bar of the section"; "length, a duration"; "velocity 1 to 127; 96 if left out") and read, write and describe it in src/mgl/{parser,format,ast_json,schema,grammar_export,grammar_fuzz,coverage}.cpp; ANCHOR is no reserved word

## Phase 3: User Story 1 - Keep my notes, fill the rest (P1)

**Goal**: every anchor is in the song. **Independent test**: `backlog.cap_0180.mgl_anchor_notes_kept`, cases `kept` and `unchanged`.

- [x] T003 [US1] Write tests/core_standalone/mgl_anchor_notes_check.cpp case `kept`: anchors with start, length and pitch; range, leap limit (7 and MAX_LEAP), no gap or overlap; other sections as without anchors; same seed, same song; text and JSON round trip; ANCHOR as a name; the check function rejects a planted song with a moved and one with a missing anchor
- [x] T004 [US1] Case `unchanged` in the same file: every plan of tests/r6/mgl/versions-v3/manifest.json exports its recorded bytes
- [x] T005 [US1] Carry the anchors in `ArrangementCell` (include/midigenesis/mgl/arrangement.h, src/mgl/arrangement.cpp) and play them with `search::anchoredMelody` in src/mgl/compiler.cpp; refuse anchors that no line joins at the first anchor
- [x] T006 [US1] Treat an anchored block as neither engine nor theme in src/mgl/{authored_leads,engine_coverage,fill,theme_isolation,transaction,directives,section_activity}.cpp

## Phase 4: User Story 2 - A wrong anchor is refused where it stands (P1)

**Goal**: line and place of the bad anchor. **Independent test**: case `refused` of the same test.

- [x] T007 [US2] Case `refused`: one plan for each row of contracts/anchor.md with code, JSON pointer and line; the JSON form gives the pointer
- [x] T008 [US2] Checks of contracts/anchor.md ("at most 64", "whole ticks", overlap, range, section, contradictions) in src/mgl/arrangement.cpp, called by validation and compilation

## Phase 5: Polish

- [x] T009 Grammar revision 8 in include/midigenesis/mgl/grammar_export.h and schema revision 10 in schema.h; corpus document tests/r6/mgl/versions/docs/r10-example-anchor.mgl; ANCHOR in docs/mgl/README.md, docs/mgl/grammar.md and docs/mgl/grammar/versioning.md; regenerate docs/mgl/grammar, docs/mgl/mgl-1.schema.json, resources/mgl/diagnostics.json, resources/MANIFEST.json, tests/resources/generated/reference/mgl/ and the corpus entries with the repository's generators; the diff holds only ANCHOR, revisions and hashes
- [x] T010 Register `backlog.cap_0180.mgl_anchor_notes_kept` in tests/mgl/CMakeLists.txt and its row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core step drops it; build; run the mgl, corpus and compiler suites
- [x] T011 Show the failures (anchor moved; dropped; ignored; bad anchor accepted; a song without anchors changed), restore the code and record them in quickstart.md

## Dependencies

T001 and T002 first; T003, T004 before T005; T007 before T008; T009 after T002; T010 and T011 last. T001 can run beside T002.

## Strategy

Both stories make the acceptance; neither ships alone.

## Phase 6: Convergence

- [ ] T012 Add to case `kept` of tests/core_standalone/mgl_anchor_notes_check.cpp: anchors that fill the whole section, one longer than a bar, one over a change of metre per spec Edge Cases (partial)
- [x] T013 Correct the edge case "same section name played more than once": a plan names each section once, a second one is refused as before, per spec Edge Cases (contradicts)
