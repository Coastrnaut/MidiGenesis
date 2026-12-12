# Tasks: Remove round wording from research living docs (cleanup lane C, wave 4)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-233-remove-round-wording/`
**Tests**: the emulation counts in quickstart.md (no code tests; doc-only).

## Phase 1: Setup

- [X] T001 Record per-file "before" counts for the wave 4 files of plan.md with `docs/lab/idea-inventory/rp-split/full/wording.py` into specs/rp-233-remove-round-wording/wave-4.md

## Phase 2: Foundational

- [X] T002 Confirm each wave 4 file exists and is identical on origin/main (`git cat-file -e`, `git diff --quiet origin/main HEAD -- <file>`); list research/paper-only candidates in specs/rp-233-remove-round-wording/wave-4.md

## Phase 3: User Story 1 - backlog and feature terms in living docs (P1)

**Goal**: rewordable live lines in the wave 4 files use the FR-003 mapping. **Independent test**: per-file count drops.

- [X] T003 [P] [US1] Reword docs/lab/paper/v2/ files of the wave 4 set (placeholders.md, sections-5-7-draft.md, rc1-*.md, limitations-prerun.md, how-to-read-the-rc1-reports.md), in-line, tokens kept
- [X] T004 [P] [US1] Reword docs/lab/eng-support/ files of the wave 4 set (opportunities-b.md, opportunities-c.md, python-check-profile.md, claims-code-delta.md, bug-audit/*.md), in-line, tokens kept
- [X] T005 [P] [US1] Reword docs/lab/paper/argument-nodes/C*.md of the wave 4 set, in-line, tokens kept
- [X] T006 [US1] Token-preservation check (ids, paths, backtick spans, quotations, line counts) for every changed line; record the result and "after" counts in specs/rp-233-remove-round-wording/wave-4.md

## Phase 4: User Story 2 - rename and history-area proposals (P2)

- [X] T007 [P] [US2] Write specs/rp-233-remove-round-wording/rename-proposal.md (RP-234): live research paths holding a round word, proposed purpose name, reader counts (research / engineering), movable yes/no and reason
- [X] T008 [P] [US2] Write specs/rp-233-remove-round-wording/history-area-proposal.md (RP-237): frozen research records, movable yes/no, reason

## Phase 5: User Story 3 - CLAUDE.md research section draft (P3)

- [X] T009 [US3] Write specs/rp-233-remove-round-wording/claude-md-draft.md (RP-236) with the proposed research-section text; CLAUDE.md untouched

## Phase 6: Polish

- [X] T010 Write specs/rp-233-remove-round-wording/status.md (proposed status per item: RP-195, RP-233, RP-234, RP-235, RP-236, RP-237, RP-303)
- [ ] T011 Create worktree .claude/worktrees/clc1 on new local branch research/clean-research-c1 from origin/main, apply the same doc edits, commit, and record before/after totals for both branches in specs/rp-233-remove-round-wording/wave-4.md

## Dependencies

T001-T002 before US1; US1, US2, US3 independent; T010 after all; T011 after T006. MVP: US1.
