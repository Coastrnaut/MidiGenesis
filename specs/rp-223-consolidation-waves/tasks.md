# Tasks: Consolidation waves, merge with no deletion (RP-223)

**Input**: Design documents from `specs/rp-223-consolidation-waves/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/wave-files.md, quickstart.md
**Tests**: no automated tests are written by this feature; checks are the searches in quickstart.md. The governance/docs
ctest run belongs to the research lead (FR-011).

## Phase 1: Setup

- [X] T001 Write the wave list docs/lab/research-review-audit/rp-223/wave-1.txt (6 lines "source -> target", 3 targets; at most 15 sources and at most 3 targets)
- [X] T002 Record before line counts of the 6 sources and 3 targets in docs/lab/research-review-audit/rp-223/wave-1-record.md

## Phase 2: Foundational (safety checks before any edit)

- [X] T003 Code-reader check: fixed-string search of the whole repository (every tracked file outside holdout paths; code includes include/ and any script under docs/lab) for each wave-1 source path finds 0 readers; result in docs/lab/research-review-audit/rp-223/wave-1-record.md
- [X] T004 Protected check: no wave-1 source or target is in docs/lab/research-review-audit/rp-189/registration-paths.txt, in an inventory.tsv row with a protected reason, in the docs/lab/research-review-audit/rp-233/allow-list.tsv kept set, or PARKED; result in wave-1-record.md
- [X] T005 Find readers: fixed-string search of docs/lab (outside docs/lab/engineering/, never any holdout path) and top-level docs for each source path and file name; list them in wave-1-record.md as "to update" or "not updated (reason)"

## Phase 3: User Story 1 - one place per topic (P1)

**Goal**: each source's content sits in its target under a "Merged from" section; each source is one pointer line.
**Independent Test**: quickstart.md steps 1 and 2.

- [X] T006 [P] [US1] Append docs/lab/prompt-kit/README.md, docs/lab/prompt-kit/test-protocol.md and docs/lab/songs/TRIAL.md to docs/lab/songwriter-guide.md, one "Merged from" section each, relative links rewritten, facts and hashes verbatim, new wording plain English with no regex (FR-008)
- [X] T007 [P] [US1] Append docs/lab/paper/researchquestions.md to docs/lab/paper/candidate-studies.md the same way
- [X] T008 [P] [US1] Append docs/lab/p1/PLAN.md and docs/lab/paper/v2/reproduction-C.md to docs/lab/paper/experiments.md the same way (end of file only; section X6 unchanged)
- [X] T009 [US1] Replace each of the 6 source bodies with the pointer line from contracts/wave-files.md (no file deleted)

## Phase 4: User Story 2 - links still work (P1)

**Independent Test**: quickstart.md steps 5 and 6.

- [X] T010 [US2] Re-point every markdown link to a wave-1 source in research-owned, non-protected, non-frozen documents to the target section
- [X] T011 [US2] Offline relative-link check over every changed file; 0 broken; result in wave-1-record.md

## Phase 5: User Story 3 - nothing protected moves (P1)

**Independent Test**: quickstart.md step 4.

- [X] T012 [US3] Compare the changed-file list with the protected lists; overlap 0; 0 deleted files; result in wave-1-record.md

## Phase 6: User Story 4 - later waves (P3)

- [X] T013 [US4] Wave 2: pick up to 15 sources for up to 3 targets with the same rules; new wave-2.txt and wave-2-record.md (research lead starts it; waits for the dangling-reader check per the ledger blocker). Done 2026-12-10: 10 sources into 4 targets (the lead's brief allowed 4), see docs/lab/research-review-audit/rp-223/wave-2-record.md
- [ ] T014 [US4] Waves 3 and later: repeat until every merge row without code readers is merged; rows with code readers wait for engineering to move their readers
- [X] T017 [US4] Wave 3: pick up to 15 more sources for up to 4 targets with no code readers or writers. Done 2026-12-10: 0 sources qualified (every remaining merge row, or its target, has a code reader or writer, a gated-record mention or an allow-list entry); reasons per candidate in docs/lab/research-review-audit/rp-223/wave-3-record.md

## Phase 7: Polish

- [X] T015 Finish docs/lab/research-review-audit/rp-223/wave-1-record.md: per source before and after line counts (source and target), readers updated, mentions not updated with reasons, summary checks
- [ ] T016 Hand to the research lead: governance/docs ctest through the build token, then commit and ledger evidence (not done by this agent)

## Dependencies

T001-T005 before T006-T009; T006-T008 can run in parallel (different targets); T009 after T006-T008; T010-T012 after
T009; T015 after T012; T013-T014 are later waves and stay unticked in this run; T016 is the research lead's.

## Implementation Strategy

MVP is wave 1 (User Stories 1-3). Later waves reuse the same steps.
