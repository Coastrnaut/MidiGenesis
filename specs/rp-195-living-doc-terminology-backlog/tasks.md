# Tasks: Living-doc terminology - backlog and feature, not round (RP-195)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-195-living-doc-terminology-backlog/`
**Tests**: none requested; checks are the quickstart steps.

## Phase 1: Setup

- [X] T001 Build the editable-file list from `docs/lab/research-review-audit/rp-189/inventory.tsv` and `out/rp-233/inventory.tsv` (spec Terms conditions 1-5), drop allow-list, registration, owner/, engineering/ and `docs/lab/research-review-audit/rp-223/wave-1.txt` paths; keep the list in the session scratchpad
- [X] T002 Confirm no editable file changed since walk commit 23c675bff (`git diff --stat 23c675bff HEAD -- <files>` empty)

## Phase 2: Foundational

- [X] T003 Read every live round word of each editable file in today's text and classify it planning use or kept use (one of: record-name, dated-fact, quote, other-meaning, path, fixed-record, id)

## Phase 3: User Story 1 - Living docs speak of the backlog (P1)

Independent test: no planning use remains in an editable file; line counts unchanged.

- [X] T004 [US1] Re-read `rp-223/wave-1.txt`, then reword the planning uses in `docs/lab/paper/README.md` (exact in-line replacement)
- [X] T005 [US1] Re-read `rp-223/wave-1.txt`, then reword the planning uses in `docs/lab/paper/reviews.md` ("Waits on" cells)
- [X] T006 [US1] Re-read `rp-223/wave-1.txt`, then reword the planning use in `docs/lab/paper/argument-map.md`
- [X] T007 [US1] Re-read `rp-223/wave-1.txt`, then reword the planning use in `docs/lab/paper/findings-backlog.md` (FB-030 placement only)
- [X] T008 [US1] Check line counts before and after for every changed file (quickstart step 2)

## Phase 4: User Story 2 - Every change and every kept word is recorded (P1)

- [X] T009 [US2] Write `docs/lab/research-review-audit/rp-235/wave-1-record.md`: changed files with lines changed and line counts, unchanged editable files with kept reasons and counts, skipped files with reasons, out-of-scope b103 section B files
- [X] T010 [US2] Compare the record with `git diff --numstat` (quickstart step 1)

## Phase 5: User Story 3 - Findings-backlog placements are kept (P2)

- [X] T011 [US3] Compare FB id list and "First raised in" count of `docs/lab/paper/findings-backlog.md` with HEAD (quickstart step 4)

## Phase 6: Polish

- [X] T012 `git status --short` shows only the files of quickstart step 3; write `specs/rp-195-living-doc-terminology-backlog/status.md`

## Dependencies

T001 -> T002 -> T003 -> T004..T007 (any order; each re-reads wave-1.txt) -> T008 -> T009 -> T010; T011 after T007; T012 last.
MVP: Phase 3. Parallel: T004..T007 touch different files but share the wave-1 re-read rule, so they run one after another.
