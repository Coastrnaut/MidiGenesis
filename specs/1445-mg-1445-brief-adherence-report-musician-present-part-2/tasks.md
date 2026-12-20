# Tasks: Brief adherence asks list (MG-1445)

**Input**: spec.md, plan.md, data-model.md, contracts/adherence-asks.md, quickstart.md

## Phase 1: Setup

- [X] T001 Confirm the touched files are outside other slots (no MGL grammar file; only include/midigenesis/analysis/brief_adherence.h, src/analysis/adherence/brief_parse.cpp, docs/cli/README.md, tests/cli)

## Phase 2: Foundational

- [X] T002 Add `struct UnmeasuredAsk {ask, source, requested, reason}` and `std::vector<UnmeasuredAsk> unmeasured` to AdherenceBrief, include it in `empty()`, and document the brief field `asks` ("array of 1..64 strings, each 1..200 characters") in include/midigenesis/analysis/brief_adherence.h

## Phase 3: User Story 1 - every ask listed with its status (P1)

**Independent test**: `cli.adherence.unmeasured_listed`

- [X] T003 [US1] In adherenceBriefFromJson (src/analysis/adherence/brief_parse.cpp) accept the field `asks` (refuse non-array or non-string with adherence.brief.type; count outside 1..64 or a trimmed length outside 1..200 with adherence.brief.value) and add unmeasured asks: prompt mood, plan mood, plan themes, each `asks` entry, role_ranges, chromaticism (data-model.md reasons)
- [X] T004 [US1] In adherenceBriefFromMgl (src/analysis/adherence/brief_parse.cpp) add unmeasured asks for GENRE, SCALE and every TEMPO/METER after the first; keep the empty-brief refusal computed before them (MGL-only labels stay refused)
- [X] T005 [US1] In briefAdherenceJson (src/analysis/adherence/brief_parse.cpp) add the `asks` part after `structure`: prompt rows, structure rows (key "not run" → unmeasured), unmeasured rows, totals met/not_met/unmeasured/total and the note; prompt/structure parts unchanged
- [X] T006 [US1] Write tests/cli/adherence_unmeasured.cmake (prompt "a dreamy ambient piece in C major at 90 bpm"; JSON brief with asks, role_ranges, chromaticism; MGL brief with GENRE and two TEMPO statements; bad asks: a wrong type exit 4, a bad value exit 5) and register `cli.adherence.unmeasured_listed` in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - existing readers unchanged (P2)

- [X] T007 [US2] Run cli.adherence, core.brief_adherence and mcp.r6_evaluate_adherence unchanged and confirm they pass

## Phase 5: Polish

- [X] T008 Document the asks part and the `asks` brief field in docs/cli/README.md (adherence section)

## Dependencies

T002 → T003, T004 → T005 → T006 → T007; T008 any time after T005.

## Implementation strategy

MVP is US1 (T002-T006); US2 is a regression run.
