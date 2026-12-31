# Tasks: Tool answers with text from a song say that it is data

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/field.md](contracts/field.md)

A task box is ticked only from a build or test log (tick rule). Tests are committed before the code.

## Phase 1: Setup

- [ ] T001 Register backlog.mg_5371.song_text_marked in tests/mcp/CMakeLists.txt (program tests/core_standalone/song_text_mark_check.cpp with the two lists of tests/ai/boundary)

## Phase 2: Shared base

- [ ] T002 The kept list tests/ai/boundary/song-text-tools.tsv: every tool of the server and of the song server once, yes or no, with place and reason (data-model.md)

## Phase 3: User Story 1, an answer with song text is marked (P1)

Independent test: backlog.mg_5371.song_text_marked, part "answers".

- [ ] T003 [US1] tests/core_standalone/song_text_mark_check.cpp: a project with a planted title and planted part, section and theme names; each answer that holds a planted text has `song_text_is_data` with the value true, also inside a
  text that is the same data; an answer without the field is equal to the tool's own answer; the tool called without the server gives no field
- [ ] T004 [US1] The names of the marked tools and the answer with the field in include/midigenesis/mcp/song_text.h and src/mcp/song_text.cpp; its use in src/mcp/protocol/server.cpp

## Phase 4: User Story 2, an answer without song text isn't marked (P1)

Independent test: the same check, part "kept list".

- [ ] T005 [US2] tests/core_standalone/song_text_mark_check.cpp: the kept list has every tool once; the marked tools are exactly its yes rows; each place stands in tests/ai/boundary/free-text-fields.tsv; metrics.catalog and
  engines.search answer without the field; so do the tools that read the planted song or plan and give none of its text (evaluate.uncertainty, evolve.rank, export.audio_preview, candidate.list). score.harmony (chord name and
  numeral), score.screen and evaluate.adherence do give song text, so they are yes rows and answer with the field

## Phase 5: User Story 3, a program can rely on the field (P2)

Independent test: the same check, part "listing".

- [ ] T006 [US3] tests/core_standalone/song_text_mark_check.cpp: tools/list describes the field as required and always true for the marked tools only; every answer of the check passes the listed description
- [ ] T007 [US3] toolListEntry and exportDocument in src/mcp/tool_registry.cpp
- [ ] T008 [US3] The sentence of contracts/field.md in docs/mcp/README.md

## Phase 6: Finish

- [ ] T009 Red log at the test commit and green log with the code; the other tests of quickstart.md; recorded tool lists renewed where one changes
- [ ] T010 Rows for the new tests in tests/test-audit.tsv, written by the build that joins the branch
- [ ] T011 The owner's yes to the description of the field and to the sentence in the guide before the feature joins

## Dependencies

T001, T002, T003, T005, T006 (one commit) before T004, T007, T008. T009 to T011 last. The first two stories belong together: a mark means something only when the others don't have it.
