# Tasks: Studio AI verbs (MG-3589)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/verbs.md, quickstart.md
**Tests**: requested (SC-001..SC-005); written beside the code, run as targeted tests (Release only).
**Depends on**: MG-3588 (route, guard, preview), MG-3590 (candidate store in the product).

## Phase 1: Setup

- [X] T001 Register `core.ai_verbs` (tests/core) and `gui.ai_verbs` (tests/gui, offscreen, TIMEOUT 300); new src/ai/*.cpp join mg_core through the module glob (re-run `cmake --preset`); add GUI files to src/gui/CMakeLists.txt
- [X] T002 [P] Create synthetic fixtures in tests/fixtures/ai_verbs/: two small chart songs (one industrial, one funk dialect) with a shared pattern used in two sections, a locked lane, a note sounding across bar 17, plus stored replies for every contract row (no holdout material, no copied songs)

## Phase 2: Foundational

- [X] T003 Write include/midigenesis/ai/verbs.h: Verb (`create|ask|section_edit|global_change`), VerbScope (section_edit: occurrenceId, laneIds, beginTick < endTick half-open; global_change: permittedFields from {pitch, velocity, length, timing, program, controllers}), VerbInput, VerbRequest (sentence <= 4000 chars verbatim, critique "none" when absent), VerbQuestion, VerbCheck, VerbOutcome
- [X] T004 Implement buildVerbRequest in src/ai/verbs.cpp: fixed section order VERB, SENTENCE, BASE, SCOPE, LOCKS, CRITIQUE, MAPS, SONG, FORMAT; UTF-8, LF, no timestamps; `ai.verb.context_overflow` above the MG-3588 limit; `ai.verb.no_chart_source` for edit verbs on a song without chart text (Ask sends MGL text); expand the chart and compare its events with the song's current events: a difference refuses edit verbs with `ai.verb.chart_stale` (lanes and bars named) and makes Ask send the current notes as MGL text with a stale-chart line (FR-018); return a VerbQuestion for the first ambiguity (section label with more than one occurrence and no selection) or control conflict (sentence tempo/key/metre differs from an explicit field)
- [X] T005 [P] Tests in tests/core/test_ai_verbs.cpp for request bytes (equal inputs give equal bytes; stored expected texts), overflow, no_chart_source, chart_stale after a manual note edit (edit verbs refused, nothing sent; Ask sends MGL of the current notes), one question at a time

## Phase 3: User Story 3 - Section edit (P1, core of proof D)

- [X] T006 [US3] Implement checkVerbReply for section_edit in src/ai/verb_reply.cpp: read the fragment with the chart reader; `ai.verb.unknown_target`; context bars must equal the base (`ai.verb.context_mismatch`); copy the pattern for the placement (MG-3573 copyPatternForPlacement), splice, rebuild; makeScopedProposal and checkAiChartNotes (`regen.outside_scope` incl. CC and bend, `regen.lock_violation`); `ai.verb.no_op`; boundary state at begin/end; keep the crossing note unchanged
- [X] T007 [P] [US3] Tests in tests/core/test_ai_verbs.cpp: one case per section_edit contract row; sibling occurrences byte-identical in chart text and score; undo restores base hash; crossing note kept
- [X] T008 [US3] Studio preview in src/gui/ai_verb_preview.cpp/.h: before/after bars, added/removed notes per lane, boundary state, conflicts (boundary conflict needs acceptance before Apply), unmet and not-checked clauses, Apply/Cancel; Apply = reserve, commit with base token, confirm (release on failure; `candidate.stale` when the song moved). The candidate is kept through MG-3590 with details: parent version, tool `ai.verb.<verb>`, provider, CLI version, call record id and request hash (FR-008)

## Phase 4: User Story 1 - Create (P1)

- [X] T009 [US1] Create request and reply in src/ai/verbs.cpp and src/ai/verb_reply.cpp: sentence + verb + format guide; reply read as a full chart in the dialect named by the sentence's genre, else the dialect picked in the preview (default industrial); diagnostics with line numbers disable Apply
- [X] T010 [US1] Route Create in src/gui/simple_compose_page.cpp to the verb panel when Claude Code is the chosen AI (local path unchanged); preview holds a root candidate in an unsaved project; Apply saves it with AI-written provenance (MG-3573 importChart); Cancel discards

## Phase 5: User Story 2 - Ask (P1)

- [X] T011 [US2] Ask in src/gui/ai_verb_panel.cpp: show the reply text; bar references that name existing bars select them (src/gui/mainwindow.cpp), others shown plain with a marker; no Apply, no candidate, no version

## Phase 6: User Story 5 - Ambiguity, decline, cancel (P1)

- [X] T012 [US5] In src/gui/ai_verb_panel.cpp show the selected provider, the verb and the scope beside the original sentence (FR-001); ask the VerbQuestion before any send (one at a time, never sent to the AI); show declines; Cancel stops the run through the MG-3588 provider cancel, writes nothing, resends nothing and records `cancelled`
- [X] T013 [P] [US5] GUI tests in tests/gui/test_ai_verbs_gui.cpp (fake claude): Create Apply/Cancel, Ask no-write, ambiguity question blocks send, decline, cancel, stale Apply, Ask after the song changed; and SC-005: a section edit reaches the preview in at most 3 actions after selecting bars (on mock backends until the MG-3588 route merges; amendments/002.md item 7)

## Phase 7: User Story 4 - Global change (P2)

- [X] T014 [US4] Global change in src/ai/verb_reply.cpp: full revised chart; compare by stable ids per field and controller; `ai.verb.field_not_permitted`; affected ranges (occurrence, lanes, bars) and per-lane changed counts for the preview; permitted fields chosen in the panel (default from the sentence, shown for confirmation)
- [X] T015 [P] [US4] Tests in tests/core/test_ai_verbs.cpp for the global contract rows and undo hash

## Phase 8: Polish

- [X] T016 Record each verb outcome with the MG-3588 call record id (FR-014) through the provider audit port in src/gui/ai_verb_panel.cpp (VerbTransport::recordOutcome seam, joined to CliStudioRoute at the MG-3588 merge; amendments/002.md items 1 and 4)
- [x] T017 Audit rows in tests/test-audit.tsv; run targeted tests (quickstart), `^(governance|docs)\.`, and the gui/core areas touched

## Dependencies

T001..T005 first. US3 before US1/US4 (shares the reply checker). US2 and US5 need only T004. MG-3588 and MG-3590 must be merged before T008, T010, T012 integrate.

## Parallel examples

T002 with T003; T005, T007, T013, T015 are separate test sections/files.

## Implementation strategy

MVP: Foundational + US3 (section edit, the core of proof D and C), then US1, US2, US5, US4.
