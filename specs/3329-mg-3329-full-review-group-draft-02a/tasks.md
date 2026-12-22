# Tasks: MG-3329 Brief read-back with field sources

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/read-back-cli.md

## Phase 1: Setup

- [X] T001 Keep specs/3329-mg-3329-full-review-group-draft-02a/RESUME.md current while the id is open; delete it in the last commit

## Phase 2: Foundational

- [X] T002 Export `numberWordsAt` from src/composer/brief.cpp in include/midigenesis/composer/brief.h (body unchanged; MG-886 tests unchanged)
- [X] T003 In currentTempi (src/ai/ai.cpp), at a word start with no digit value, read number words (value 10..999) followed by a tempo unit as a stated tempo whose text runs from the first word to the unit end; update the tempo grammar comment in include/midigenesis/ai/ai.h
- [X] T004 Create include/midigenesis/ai/brief_readback.h and src/ai/brief_readback.cpp: `ReadBackField{field, value, source, span, preset}` ("stated implies a non-empty span; default implies a non-empty preset; edited has empty span and preset"), `ReadBackEdits{tempo, key, meter, bars}`, `BriefReadBack{prompt, preset, fields (exactly six: tempo, key, metre, length, sections, instruments), unresolved}`, `briefReadBack(prompt, edits, seed)`, `readBackJson` (schema `mg.brief_readback/1`), `readBackText`

## Phase 3: User Story 1 - see how the brief was read (P1)

**Independent test**: backlog.mg3329.ac01_word_tempo_span, ac02_omitted_fields_default, ac05_no_send and the CLI text/json/no-file tests pass.

- [X] T005 [US1] tests/core_standalone/brief_readback_check.cpp mode `fields`: draft fixtures (AC-1 "a lazy ninety beats a minute groove in D minor"; AC-2 "calm piano piece in D minor"; tempo word "slow lofi hip hop"); no stated field without a span; unresolved words equal ai::unsupportedPromptWords
- [X] T006 [US1] Same check, mode `nosend`: a counting mock PlanProvider is created and never handed to the read-back; 0 sends; the read-back has no provider parameter
- [X] T007 [US1] `generate --read-back [--json]` in src/cli/main.cpp before the --out check: needs --prompt (exit 2 "--read-back needs --prompt"); ignores --out/--project with the notice; usage line updated
- [X] T008 [US1] Register backlog.mg3329.ac01_word_tempo_span, ac02_omitted_fields_default, ac05_no_send (tests/core/CMakeLists.txt) and cli.mg3329.read_back_text, cli.mg3329.read_back_json, cli.mg3329.read_back_writes_nothing, cli.mg3329.read_back_needs_prompt (tests/cli/CMakeLists.txt)

## Phase 4: User Story 2 - correct one field (P1)

**Independent test**: backlog.mg3329.ac03_edit_one_field and cli.mg3329.edit_used_by_generate pass.

- [X] T009 [US2] Check mode `edits`: for each of tempo, key, metre and bars, the read-back with the edit differs from the unedited one only in that field (and sections for bars), whose source is edited
- [X] T010 [US2] Register backlog.mg3329.ac03_edit_one_field and cli.mg3329.edit_used_by_generate (generate with --key E:minor writes a song whose prompt key line says overridden by --key E:minor)

## Phase 5: User Story 3 - equivalent phrasings (P2)

- [X] T011 [US3] Check mode `equivalent`: "ninety BPM", "90 beats per minute", "ninety beats a minute", "90 bpm" give identical fields apart from the span; "ninety people" states no tempo
- [X] T012 [US3] Register backlog.mg3329.ac04_equivalent_phrasings

## Phase 6: Polish

- [X] T013 Build mg_core_tests and midigenesis; run `^(backlog\.mg3329\.|cli\.mg3329\.|core\.prompt_key|backlog\.mg3381\.|cli\.prompt_tempo_|cli\.prompt_fields\.|core\.r6_prose_tempo_units)`
- [X] T014 Planted faults: drop the span of a stated tempo (ac01 fails); an edit that resets the tempo to default (ac03 fails); revert both
- [X] T015 Regenerate the interface index (new schema literal, new flag) and run the interface-index and test-honesty checks

## Dependencies

T002 -> T003 -> T004 -> US1 (T005-T008) -> US2 (T009-T010) -> US3 (T011-T012) -> T013-T015. The check file is shared, so the story tasks run in order.

## Strategy

MVP is US1; US2 and US3 extend the same check.

## Phase 7: Convergence

- [ ] T016 Make the text read-back match contracts/read-back-cli.md: an edit reads `(edited)` and a tempo word reads `(inferred from "<word>", low end|high end|default of preset <id>)` by the word's kind, in src/ai/brief_readback.cpp, with tests/cli/brief_read_back.cmake updated per contracts/read-back-cli.md (partial)
