# Tasks: Document cut after X06, the deletion wave (RP-194)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-194-document-cut-after-x06/`
**Tests**: none requested; quickstart checks are the tests.
**Rules for every task**: never list or search a holdout path or `out/`; no deletion, move or rename before X06 and the
owner's per-path approval; no build, binary, token, ctest or money for this feature's agents; no commit (the research
lead commits); no edit to frozen, registered, engineering or lead-owned files; plain English, no regex patterns.
F = `docs/lab/research-review-audit/after-t6/rp194-document-cut.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, predecessors and how each counts as met, sources with commit, the fixed-part / Waves-part rule) in `docs/lab/research-review-audit/after-t6/rp194-document-cut.md`

## Phase 2: Foundational

- [X] T002 Write the Definitions section of F (research count, research targets, total, protected file, parked record, emptied file, reader, archive copy, per-path approval, X06) matching spec §Terms

## Phase 3: User Story 1 - Protocol fixed before any deletion (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Write the five deletion conditions (a)-(e) and the protected-files section (registered, frozen, parked, owner rule list; "protected classes never delete"; "no archive copy of a non-parked file, content reached by commit sha") in F
- [X] T004 [US1] Write the counting rule (owner's rule, pages / files / protected reported; B16 MG-1126 when it exists, else `git ls-files` count) and today's baseline source (doc-cut-decision-packet.md §2) in F
- [X] T005 [US1] Write the record-survival list rule (FR-011) and the approval record format (quoted owner words, EST time, relay, list or path named; "a general go ahead without a list is not an approval") and the wave procedure (build list, check readers with fixed-string searches, engineering pairs, delete in one commit, counts, governance/docs ctest via build token, fix or revert on failure) in F
- [X] T006 [US1] Write the empty Deletion list table (path, class, action, wave record, readers, re-point change, approval reference, decision, reason) and the Waves part ("No wave yet") and the deviation-note slot in F
- [X] T007 [US1] Write the reader-index text for REG:L-07 and R19-37 (research supplies text, the lead writes the index) as a short section of F
- [ ] T008 [US1] Record F's commit sha in F and status.md once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Deletion waves after X06 (P2)

**Independent test**: quickstart steps 3-5 on each wave commit.

- [ ] T009 [US2] Fill the Deletion list from the RP-189 inventory at a named commit and the RP-223 wave records (blocked: RP-189, RP-223)
- [ ] T010 [US2] Obtain per-path owner approval for the list, recorded verbatim (blocked: X06, owner)
- [ ] T011 [US2] Run each wave: re-point readers, pair engineering readers (MG-1099), delete approved files in one commit, check 0 archive copies and 0 dangling readers, append the wave record (blocked: X06, approval, MG-1099)
- [ ] T012 [US2] Sign the record-survival list (sha256 of every protected file and research record before and after, all equal; hashes only, contents not read) for each wave in F (blocked: each wave)
- [ ] T013 [US2] Record final counts (research ≤ 19, total < 40, or the shortfall with reasons) with B16 / MG-1126 or a `git ls-files` count (blocked: last wave)

## Phase 5: Polish

- [X] T014 Write `specs/rp-194-document-cut-after-x06/status.md` (files, tasks done and blocked, checklist counts)
- [X] T015 Run the quickstart steps that apply before X06 (steps 1, 2, 3, 6)

## Dependencies

T001 -> T002 -> US1 tasks (same file F, in sequence) -> T014, T015. T008 waits on the research lead. US2 waits on
RP-189, RP-223, X06, owner approval and MG-1099, in order T009 -> T010 -> T011 -> T012 -> T013.

## Parallel opportunities

None now (one file). After X06, engineering re-points (MG-1099) run beside research's re-points within a wave.

## Implementation strategy

MVP = US1 now (protocol fixed and committed before any deletion); US2 after X06.
