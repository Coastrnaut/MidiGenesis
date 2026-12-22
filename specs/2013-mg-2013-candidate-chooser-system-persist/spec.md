# Feature Specification: Waiting candidates survive unrelated edits; CLI and studio decide alike (MG-2013, CAP-0438)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2013 "candidate chooser, system: persist". AC-1: a candidate whose base changed by an unrelated edit on the same track is rebased and stays approvable (test `orchestration.candidate_rebase_unrelated`; fail: refused as stale). AC-2: a candidate decision made in the CLI shows as the same event in the GUI, and the CLI and the GUI accept the same selection granularity (whole candidate or a selection) for a commit (test `candidate.cli_gui_parity`; fail: the CLI commits the whole candidate while the GUI accepts a selection, so the same decision gives different songs).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Which CLI command gains the selection? → A: The workspace command line's candidate promotion (`promote`), with new `--tracks` and `--bars` options; given either, it uses the studio's part-acceptance step (preview, then apply with the reviewed token and the preview's content hash) instead of a whole-candidate merge. A `--part` flag alone takes the whole candidate through the same part-acceptance step (as the studio's A/B panel does), so the "whole" case of the parity check compares like with like. Without any of these it behaves as today (whole-candidate promotion).
- Q: What does "the same event" compare? → A: The stored version's content hash and the decision row's kind and rationale; ids, times and the free-text label given by the caller are excluded. The CLI uses the studio panel's label "accept part of candidate" by default.
- Q: Is the MCP song tool changed too? → A: No; MCP parity is a further split (MG-2013 part 3), so this feature changes only the workspace command line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unrelated edit does not strand a waiting candidate (Priority: P1)

A candidate for bars 9-12 of the bass waits in the approval inbox. The person then edits bar 2 of the same bass track. Today the candidate is marked stale and approving it is refused. With this feature the system checks the candidate against the new song; when nothing it changes or depends on was touched, it is carried onto the new song automatically and waits there, approvable, with the original kept as history.

**Why this priority**: most edits are unrelated to a waiting candidate; refusing them all wastes the person's work.

**Independent Test**: candidate on bars 9-12 of track Bass; edit a note in bar 2 of Bass; run the system rebase; the inbox shows one approvable candidate on the new song with the same changed notes, and approving it gives the new song plus the candidate's notes.

**Acceptance Scenarios**:

1. **Given** the unrelated edit, **When** the rebase runs, **Then** the candidate waits rebased and approvable.
2. **Given** an edit that touches the candidate's bars or notes, its chords, or a lock it depends on, **When** the rebase runs, **Then** it is not carried; the recorded conflict reasons are shown and it stays stale.
3. **Given** the planted fault that skips the rebase, **When** the test runs, **Then** the candidate is refused as stale and the test fails.

---

### User Story 2 - The command line and the studio decide alike (Priority: P2)

The person accepts part of a compared candidate (chosen tracks within a bar range) in the studio. The same choice made from the command line today can only take the whole candidate. With this feature the command line accepts the same selection (whole candidate, or tracks and a bar range), previews the same result, and records the same decision, so the studio's history shows a CLI decision exactly as if it had been made in the studio.

**Why this priority**: two entry points that give different songs for the same decision break trust in both.

**Independent Test**: on two identical songs, accept the same selection once through the command line and once through the studio's acceptance step; the resulting songs are identical and the decision records match apart from ids and times.

**Acceptance Scenarios**:

1. **Given** a selection of tracks and bars, **When** it is accepted from the CLI and from the studio, **Then** both results have the same content and the same decision rationale.
2. **Given** no selection, **When** the CLI accepts, **Then** the whole candidate is taken, as today.
3. **Given** an unsafe selection (problems in the preview), **When** the CLI applies it, **Then** it is refused as in the studio and nothing is written.
4. **Given** the planted fault (CLI ignores the selection), **When** the test runs, **Then** the two songs differ and the test fails.

### Edge Cases

- Rebase: a whole-track property change on the candidate's track counts as related (not carried). A read-only workspace stores nothing. Running the rebase twice adds nothing.
- Rebase: mock candidates stay labelled mock; no provider is called; the system never approves.
- CLI selection: bars out of order or an unknown track are refused with the studio's selection error; the preview writes nothing; apply needs the reviewed version token and the preview's content hash.
- Older projects and stored decisions replay unchanged; a CLI decision without a selection is recorded as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An edit is unrelated to a waiting candidate when the existing candidate re-check finds no reason (no shared bars of the same track, no shared note, no read dependency, lock, constraint, plan or track change).
- **FR-002**: The system rebase MUST carry every waiting, undecided, stale candidate with an unrelated head onto the head as a new approvable candidate, keep the original as history and record the outcome; related heads MUST record the conflict reasons and stay stale.
- **FR-003**: The system rebase decides nothing, approves nothing, calls no provider and stores nothing twice.
- **FR-004**: The CLI candidate acceptance MUST accept the same selection as the studio (tracks and a bar range, or the whole candidate), with a preview that writes nothing and an apply that checks the reviewed version and preview hash.
- **FR-005**: A CLI selection acceptance MUST store the same kind of version and decision as the studio's acceptance step, with the same rationale shape, so the studio shows it as the same event.

### Key Entities

- **Rebase outcome**: original, checked version, new candidate or reasons.
- **Acceptance selection**: tracks (empty = all) and a bar range.

## Success Criteria *(mandatory)*

- **SC-001**: For the unrelated-edit case, 1 approvable rebased candidate with identical changed notes; 0 for each related case.
- **SC-002**: CLI and studio results for 3 selections (whole, one track, tracks plus bars) have identical content hashes and decision rationales.
- **SC-003**: Existing CLI promote and selective-acceptance tests pass unchanged.

## Assumptions

- AC-1 reuses MG-2010's system re-preview helper and widens its filter from equivalent heads to any stale head (MG-2010 lands first; otherwise this feature adds the helper).
- The studio inbox calling the rebase after a refresh, and the studio rendering checks, are splits for the studio window slot (src/gui).
- Estimated about 4 hours in total: proposed split, AC-1 (about 1.5 h) here and AC-2 (about 2.5 h, CLI) as MG-2013 part 2.
- No metric registry rows; nothing the CHART reads.
