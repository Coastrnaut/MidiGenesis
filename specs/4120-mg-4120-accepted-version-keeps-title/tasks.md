# Tasks: Accepting or merging keeps the title (MG-4120)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/title-and-metre.md, quickstart.md
**Tests**: required (fault brief: a test on the user's way for each AC, each with its planted fault)

CTest regex: `^ws\.mg4120_|^cli\.ws\.mg4120_title_chain$|^ws\.merge_song_parts$|^core\.workspace_selective_merge`

Planted fault PF-1 (AC-1, "today's merge"): the staged merge of the composed draft with the current title put back
(`proposed.score.title = current.score.title`, `applied` without "title") must fail the title check of the test, which
prints "PF-1 today's merge: title Untitled (caught)".

## Phase 1: Setup

- [X] T001 Register `ws.mg4120_title_merge` (mg_core_tests, `mg4120_title_merge_check`, PASS "mg4120_title_merge_check: OK") and `cli.ws.mg4120_title_chain` (`cmake -DWS=$<TARGET_FILE:midigenesis_ws> -DWORK=... -P tests/cli/ws_mg4120_title_chain.cmake`, PASS "mg4120_title_chain: OK", TIMEOUT 900, Qt PATH environment as cli.compose.title_from_brief, only `if(TARGET midigenesis_ws)`) in tests/merge_faults_r7.cmake

## Phase 2: User Story 1 - the accepted draft brings its title (P1)

- [X] T002 [US1] In the song-wide block of `mergeEnvelopes` (src/workspace/selective_merge.cpp, beside the tempo and key lines) add `takeWhole("title", change(is.title == bs.title, is.title == cs.title, cs.title == bs.title), [&](Composition& s) { s.title = is.title; })`
- [X] T003 [US1] Header comment of the left-out parts in include/midigenesis/workspace/selective_merge.h: title (taken / both_changed / outside_scope) and the empty-song metre, contract specs/4120-.../contracts/title-and-metre.md
- [X] T004 [P] [US1] tests/core_standalone/mg4120_title_merge_check.cpp: mergeEnvelopes with common "Untitled", current "Untitled", incoming "Glass Harbour" -> title taken, "title" in applied; PF-1; same title -> nothing; and the doors: runMergeAction merge and promote (an assistant candidate saved with saveCandidate) and DocumentBridge stageMerge + commitMerge store a main song titled "Glass Harbour"
- [X] T005 [US1] tests/cli/ws_mg4120_title_chain.cmake: create, `compose --brief "a slow waltz titled \"Glass Harbour\"" --form "A:4,B:4" --rounds 0 --json` (proposal branch and hash), promote preview (target token, `taken` contains "title"), promote with `--base <token> --apply`, `export --out main.mid --format mid`: the file's bytes contain the title text (hex of "Glass Harbour") and, since the waltz brief gives 3/4 and main is empty (US5), the 3/4 time signature (hex ff58040302)

## Phase 3: User Story 2 - both changed (P2)

- [X] T006 [P] [US2] mg4120_title_merge_check.cpp: common "Untitled", current "Harbour Lights", incoming "Glass Harbour" -> title stays "Harbour Lights", left_out {title, both_changed}

## Phase 4: User Story 3 - part-merge (P2)

- [X] T007 [P] [US3] mg4120_title_merge_check.cpp: MergeScope with one track, then a bar range -> title stays, left_out {title, outside_scope} (2 of 2)

## Phase 5: User Story 4 - the draft holds its title (P2)

- [X] T008 [US4] ws_mg4120_title_chain.cmake: before the promote, `export --branch <proposal> --out draft.mid --format mid`: the file contains "Glass Harbour"

## Phase 6: User Story 5 - empty song takes the metre (P3)

- [X] T009 [US5] In the song-wide block replace the metre line: when the current song has no note in any track (judged on `current.score` before the merge), `takeWhole("metre", change(sameMetre(is, bs), sameMetre(is, cs), sameMetre(cs, bs)), [&](Composition& s) { takeMetre(s, is); })` with a new helper `takeMetre(song, from)` beside `takeTempo` (song's tempos, from's meters); otherwise the MG-3563 line unchanged (`leave("metre", how == 2 ? "both_changed" : "metre_not_merged")`)
- [X] T010 [P] [US5] mg4120_title_merge_check.cpp: empty current in 4/4, incoming 6/8 -> merged in 6/8, "metre" in applied; part-merge -> left_out {metre, outside_scope}; current with notes -> 4/4 and {metre, metre_not_merged}; both changed -> {metre, both_changed}
- [X] T011 [US5] ws_mg4120_title_chain.cmake: a second workspace, `compose --brief "a lively jig" --form "A:4,B:4" --rounds 0 --json`, promote with apply, export main: the file has the 6/8 time signature event (hex ff58040603)

## Phase 7: Polish

- [X] T012 Build (after the gate) only `mg_core_tests` and `midigenesis_ws` through the token, run the regex with -DPOOL=test (met: built and run by the gate on 2545c2dbc6, not by a token run: ws.mg4120_title_merge, cli.ws.mg4120_title_chain, ws.merge_song_parts, core.workspace_selective_merge_standalone passed, judged by the independent reader 2026-12-23)

## Dependencies

T002 before T004-T007; T009 before T010-T011. T004, T006, T007, T010 are one new file; T005, T008, T011 one script.
