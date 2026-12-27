# Tasks: Find and erase personal words in the prompt history beyond ASCII (MG-1298)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/history-erase.md

**Test regex (targeted run)**: `^(backlog\.cap_0012\.ac01_history_erase_beyond_ascii|core\.composer_history|core\.text_fold|test_prompt_history_sqlite|test_prompt_history_panel)$` (the panel test runs because the panel's search now uses the wider rule; QT_QPA_PLATFORM=offscreen)

Planted workspaces only; no provider is contacted.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1298-mg-1298-privacy-provider-proposal-review-musician-measure/RESUME.md
- [ ] T002 Check whether include/midigenesis/core/text_fold.h exists on the branch (MG-1328); if not, add it with src/core/text_fold.cpp exactly per specs/1328-mg-1328-privacy-provider-privacy-verification-report-operator-operat/contracts/payload-report.md (shared helper; MG-1328 then reuses it)

## Phase 2: Foundational

- [ ] T003 Declare `ErasePreviewEntry`, `ErasePreview`, `previewPromptErase`, `eraseMatchingPrompts` with contract comments in include/midigenesis/composer/prompt_history.h, and update the header comment and the `promptMatches` comment to the wider rule (U+0000..U+058F one-to-one folding; other scripts exact)

## Phase 3: User Story 1 - search finds case variants beyond ASCII (P1)

**Independent test**: `backlog.cap_0012.ac01_history_erase_beyond_ascii` (search part)

- [ ] T004 [US1] In src/composer/prompt_history.cpp replace `lowerAscii`/`contains` in `promptMatches` with `mg::text::containsFolded`; keep the query validation of `searchPrompts` unchanged
- [ ] T005 [US1] Seeded history builder in tests/core_standalone/history_erase_check.cpp: entries "Zoë" (twice, identical briefs), "ZOË", "zoë", "Ålesund", "ÅLESUND", "Straße", "Ζωή"/"ΖΩΉ", "Дарья"/"ДАРЬЯ", one unrelated entry, one unreadable entry (planted bad briefJson), on a song with three branches and several versions (MemoryWorkspaceStore)
- [ ] T006 [US1] Search cases in tests/core_standalone/history_erase_check.cpp: acceptance scenarios 1-4 of User Story 1 (ß not matched to SS), MG-450 ASCII examples unchanged

## Phase 4: User Story 2 - preview, then erase exactly those (P1)

**Independent test**: `backlog.cap_0012.ac01_history_erase_beyond_ascii` (erase part)

- [ ] T007 [US2] `previewPromptErase` in src/composer/prompt_history.cpp: one read; query "1..200 bytes, valid UTF-8, no control characters, at least one letter or digit" (else `composer.history.query`); readable live matches newest first; `excerpt` = first 80 characters of the description cut between letters (`text::cutBetweenLetters`); `duplicateOf` = seq of the oldest entry with byte-identical `briefJson`; `unreadable` = live entries whose brief does not parse; `fingerprint` = SHA-256 hex of the ascending matched seqs joined by ","
- [ ] T008 [US2] `eraseMatchingPrompts` in src/composer/prompt_history.cpp: person only (`composer.history.not_permitted`), read-only refused, one write transaction that recomputes the matches from `promptHistory()`, refuses `composer.history.empty` (0 matches) and `composer.history.stale` (fingerprint differs), calls `StoreTransaction::erasePrompt` for each seq and commits once; returns the notice of contracts/history-erase.md with the count
- [ ] T009 [US2] Erase cases in tests/core_standalone/history_erase_check.cpp: preview lists 4 Zoë matches with one duplicate mark and the unreadable entry; erase leaves 4 dated markers; a new search finds 0; no stored promptText/briefJson contains the word in any case (SC-002); a match recorded after the preview gives `composer.history.stale` with nothing erased; agent, read-only, empty and letterless queries refused with nothing written; 5000-entry preview and erase each under 2 s (SC-005); the check builds no provider object, so nothing can be sent (FR-006)

## Phase 5: User Story 3 - music untouched (P1)

**Independent test**: `backlog.cap_0012.ac01_history_erase_beyond_ascii` (music part)

- [ ] T010 [US3] In tests/core_standalone/history_erase_check.cpp, a before/after snapshot of every revision of every branch (envelope hash and decoded notes: track id, pitch, start, length, velocity), every event, decision, session, candidate and audit row via the store reader; the two snapshots are identical after the erase (SC-003)

## Phase 6: User Story 4 - the ASCII-only plant (P1)

- [ ] T011 [US4] In tests/core_standalone/history_erase_check.cpp, a planted ASCII-only matcher (the MG-450 `lowerAscii` substring rule) run through the same preview-and-erase flow on a fresh seeded history; assert it leaves the "ZOË" entry with the word (plant detected) and print "plant detected"; the check fails if the plant erases everything

## Phase 7: Polish

- [ ] T012 Register `backlog.cap_0012.ac01_history_erase_beyond_ascii` (program `history_erase_check`, PASS_REGULAR_EXPRESSION "history_erase_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; add a row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [ ] T013 Build mg_core_tests, run the test regex above (MG-450's `core.composer_history` and `test_prompt_history_sqlite` must pass unchanged), fill a Results note in specs/1298-mg-1298-privacy-provider-proposal-review-musician-measure/plan.md, delete RESUME.md

## Dependencies

T002 → T004; T003 → T004 → T005 → T006; T003 → T007 → T008 → T009; T009 → T010; T005 → T011; T012, T013 last.
Parallel: T002 and T003 (different files). All checks share one test file (sequential).

## Strategy

MVP: US1 + US2 (search and erase); US3 and US4 complete the acceptance. GUI split: the history panel's "Erase all
matches..." action (src/gui/prompt_history_panel.cpp) needs a new id in the studio window slot.
