# Tasks: A proposal can still be merged after an earlier tempo change (MG-4156)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stale-tempo.md, quickstart.md in this folder
**Tests**: required (fault brief: a test on the user's way for each AC, each with its planted fault)

CTest regex for this feature:
`^ws\.mg4156_|^backlog\.cap_0534\.ac02_stale_candidate_check$|^backlog\.cap_0534\.ac02_stale_proposal_merged_when_asked$`

Planted fault PF-1 (AC-1, "today's refusal"): the context rule applied to the head **with its own tempo**
(`contextFindings(base, head, read)`, what checkStaleCandidate does today) must give a `meter` finding for a tempo change at
the first bar and inside the proposal's bars; the test prints "PF-1 today's rule: ... (caught)".

## Phase 1: Setup

- [X] T001 Register `ws.mg4156_stale_tempo` (mg_core_tests, `mg4156_stale_tempo_check`, PASS "mg4156_stale_tempo_check: OK", TIMEOUT 300) in tests/merge_faults_r7.cmake

## Phase 2: Foundational

- [X] T002 In src/workspace/stale_edit.cpp add, in the anonymous namespace, `sameTempo(a, b)` (tempo lists equal by tick and microseconds per quarter, and `tempoDeclared` equal) and `withTempoOf(song, from)` (song with `from`'s tempo list and `tempoDeclared`, its own metre list and ppq)

## Phase 3: User Story 1 - a tempo change does not make a proposal stale (P1)

**Independent test**: tempo change on main at the first bar, inside and after the proposal's bars; `--merge-stale` merges 3 of 3 and keeps the new tempo.

- [X] T003 [US1] In `checkStaleCandidate` (src/workspace/stale_edit.cpp:197) call `contextFindings(base, withTempoOf(head, base), read)` instead of `contextFindings(base, head, read)`
- [X] T004 [US1] Update the header comment of `checkStaleCandidate` in include/midigenesis/workspace/stale_edit.h (tempo never counts; tempo clash; contract specs/4156-.../contracts/stale-tempo.md)
- [X] T005 [US1] In tests/workspace/stale_edit/stale_candidate_check.cpp change the MG-2169 line "tempo inside the bar of the changed note" from REFUSED to CHECK ok, with a comment naming MG-4156
- [X] T006 [P] [US1] tests/core_standalone/mg4156_stale_tempo_check.cpp: rule cases (three positions merged via mergeEnvelopes + checkStaleCandidate, merged tempo equals the head's), PF-1, and `checkProposal` through a MemoryWorkspaceStore service (assistant candidate saved with `saveCandidate` from the head, tempo edit on main) giving state `fits`; a change of only the declared-tempo flag also merges (analyze C3)
- [X] T007 [US1] tests/cli/studio/roles/roles_check.cpp mode merge_stale: stage a proposal, change main's tempo (ManualEdit), accept with `--merge-stale` and the reviewed base: exit 0, `stale_check.status` "passed", the proposal's note in the song, `bpmAt(0)` is main's new tempo

## Phase 4: User Story 2 - a tempo clash asks which one counts (P2)

**Independent test**: proposal at 90, main at 100 (from 120): refused, both tempos named, nothing stored.

- [X] T008 [US2] In `checkStaleCandidate`, after the context and new-track checks and before `newClash`: when `!sameTempo(candidate, base) && !sameTempo(head, base) && !sameTempo(candidate, head)` return `Error{"ws.merge.conflicts", "the song and the proposal both changed the tempo (the song <A> bpm, the proposal <B> bpm); choose in the studio"}`; <A>/<B> = `bpmAt(0)` written as a whole number when integral, else one decimal, plus " with 1 later change" / " with N later changes" when the tempo list has N > 0 entries after tick 0 (analyze A1)
- [X] T009 [US2] In `checkProposal` (src/workspace/stale_parts.cpp:93) set `out.state = "conflict"` when the refusal code is `ws.merge.conflicts`, else "stale" as before
- [X] T010 [P] [US2] mg4156_stale_tempo_check.cpp: clash refused with both tempos in the message; same value merged; only the proposal changed it: merged with the proposal's tempo; `checkProposal` gives `conflict` / `ws.merge.conflicts`
- [X] T011 [US2] roles_check.cpp merge_stale: a proposal staged with tempo 90 (a `stage` variant taking a change function), main changed to 100, `refused(..., "ws.merge.conflicts", "both changed the tempo")`. Fallback (analyze C1): if the role run refuses a tempo change, the proposal is recorded as the role run records it (`saveCandidate` by the assistant plus the proposal event of the role run) and the test says which way it went

## Phase 5: User Story 3 - metre still judged (P2)

- [X] T012 [P] [US3] mg4156_stale_tempo_check.cpp: metre change at bar 2 refused `ws.proposal.context_stale` naming "meter"; metre plus tempo change refused for the metre and the message does not contain "tempo"; `checkProposal` gives `stale` / `ws.proposal.context_stale` for the metre change (analyze C2, SC-004)

## Phase 6: User Story 4 - skipped notice (P3)

- [X] T013 [US4] In `cmdProposalsAccept` (src/cli/studio/studio_proposals.cpp) after a successful `runMergeAction` (dry run included): when `--merge-stale` was not given and the report's `ancestor_revision` differs from `target.revision`, set `stale_check` = {status "skipped", proposal_base, head, note "the head moved since the proposal was made; the check of changes around it and of clashes was not run; run it with --merge-stale --base <proposal_base> --dry-run"}
- [X] T014 [US4] In the accept command's output schema (studio_proposals.cpp:493) add "skipped" to the status enum and a "note" string property
- [X] T015 [US4] roles_check.cpp merge_stale: the existing line "accept against the newest version" now expects `stale_check.status` "skipped" with proposal_base = beforeChord and head = the newest version; the unmoved first accept (proposal_accept mode) keeps no stale_check

## Phase 7: Polish

- [X] T016 Build (after the gate) only `mg_core_tests` and `midigenesis_ws` through the build token, run the regex above with -DPOOL=test (reader tick02, 2026-12-24: gate 2 test-product.log, ws.mg4156_stale_tempo, backlog.cap_0534.ac02_stale_candidate_check, backlog.cap_0534.ac02_stale_proposal_merged_when_asked Passed)
- [X] T017 Check the generated command catalog/schema references (tests/resources/generated/reference/cli/command-catalog.md) for the stale_check enum; regenerate only if a check requires it (reader tick02, 2026-12-24: tests/resources/generated/reference/cli/command-catalog.md:4550-4555 lists "skipped")

## Dependencies

T002 before T003, T008. T003 before T005-T007. T008-T009 before T010-T011. T013-T014 before T015. T016 last.
Parallel: T006, T010, T012 are one new file (written together); roles_check.cpp tasks T007, T011, T015 are one file.

## Implementation strategy

US1 first (the fault), then US2 and US3 in the same new test, then US4. One build after the gate.

## Phase 8: Convergence

- [X] T018 In tests/cli/studio/roles/roles_check.cpp mode merge_stale, accept a freshly staged proposal against the
  unmoved head without `--merge-stale` and check exit 0, applied, and no `stale_check` object in the answer (the second
  half of SC-005, "an accept against an unmoved head reports no check"; today only the moved-head case is asserted), per
  SC-005 (partial)

- [X] T019 Reader's finding (2026-12-22): the tempo-clash refusal said "choose in the studio", but the merge window has no tempo
  choice (merge_dialog.cpp:141-143). The message in `checkStaleCandidate` (stale_edit.cpp) now names the two ways that exist;
  mg4156_stale_tempo_check asserts both and the absence of "choose in the studio"; roles_check merge_stale accepts the refused
  proposal on the newest version (exit 0, the note comes, the song keeps 110 bpm). FR-003, US2 AC1, plan and contract reworded per FR-003
- [X] T020 Reader's finding (2026-12-22): 92.25 bpm was shown as 92.3, and a song set to 92.3 was refused again. `tempoText`
  (stale_edit.cpp) now shows the fewest decimals, up to 6, that give back exactly the stored tempo when typed in; tests for 92.25
  (shown 92.25, setting it merges) and 92.3 (shown 92.3, and the two read apart) in mg4156_stale_tempo_check per FR-003

## Phase 9: Reader II (2026-12-23)

- [X] T021 src/workspace/stale_edit.cpp: the refusal writes every later tempo change with its place (eight, then the number of the rest and
  the first difference) and names a way to the proposal's tempo that works; a proposal that only declares its tempo is no clash.
  mg4156_stale_tempo_check (checkLaterTempos) and roles_check merge_stale follow both ways to the end per FR-003, US2 AC4, AC5, SC-002.
  Planted fault: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4156-later-tempos.patch (reader PL, 2026-12-24: plant log spec-handover/MG-4156-plants-run-2026-12-24/planted-4156-later-tempos.log: ws.mg4156_stale_tempo and backlog.cap_0534.ac02_stale_proposal_merged_when_asked fail; baseline-07363538.log 3 of 3 passed)
- [X] T022 docs/cli/README.md, "What no longer fits": the tempo clash with its two ways, and `skipped` (reader tick02, 2026-12-24: docs/cli/README.md:88-91)

## Phase 10: Convergence

- [x] T023 (green: ws.mg4156_stale_tempo no. 5766 Passed in gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c. Red with both patches at fd0f5788e4, each at line 246, and green again after it: C:/GIT/MidiGenesis-tmp/closeout/plant-MG-4156-T023-slow.log, sha256 809c94f01b, and plant-MG-4156-T023-alike.log, sha256 97a71ac1c8. The slow-tempo patch ran in its repaired form, closeout/plants-night-patches/4156-slow-tempo-no-place-repaired.patch, because the named one doesn't compile: the same fault, only a function kept in use. The test stops at its first failure, so only the case at the start of the song was seen red; the case at bar 3 was only seen green. Independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-4156 T023", sha256 70e3f89516, read at ee3f57000f) Name the first differing place when a tempo of either version is under 8 bpm (`firstTempoDifference`, src/workspace/stale_edit.cpp; at that place the tempo has the decimals that tell the two apart), and prove it with the cases of checkLaterTempos (15,000,000 against 15,000,001 microseconds, at the start and at bar 3) in ws.mg4156_stale_tempo, red with planted-4156-slow-tempo-no-place.patch and planted-4156-place-reads-alike.patch per FR-003 (partial)
