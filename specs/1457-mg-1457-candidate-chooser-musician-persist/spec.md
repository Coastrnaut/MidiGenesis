# Feature Specification: Keep valid work when a later step fails (MG-1457, CAP-0136)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1457 "candidate chooser, musician: persist". AC-1 earlier valid candidates stay listed and auditionable after a stream or run fails (`gui.candidate_browser.keep_after_failure`); AC-2 after one approval a disjoint pending candidate stays approvable on the new base (`gui.approval_inbox.disjoint_stays_approvable`); AC-3 when the arrangement step fails after a valid plan, the plan is kept and playable (`core.candidate.salvage_plan_on_arrangement_failure`); AC-4 a prior variation from the palette can be reused on a region without replacing the rest (`gui.variation_palette.reuse_region`).

## Scope of this feature and its parts

This feature delivers AC-3 in the core first (one test, `core.candidate.salvage_plan_on_arrangement_failure`). The other three acceptance tests are studio-window tests (`gui.*`) and stay open parts of this feature (ruling 580; tasks T011 to T013). It is recorded only when all four are met. **Today AC-1, AC-2 and AC-4 are open, so the feature stays pending, also when AC-3 is built and green.** The open parts:

- **MG-1457 part B (studio window slot)**: AC-1 `gui.candidate_browser.keep_after_failure`. Core support already exists: stored candidates are durable and a failed run deletes none; this part adds the browser behaviour and the test.
- **MG-1457 part C (studio window slot)**: AC-2 `gui.approval_inbox.disjoint_stays_approvable`. Depends on the core rebase of a candidate whose base moved by an unrelated edit (MG-2013 AC-1, `orchestration.candidate_rebase_unrelated`, in this group).
- **MG-1457 part D (core + studio window slot)**: AC-4 `gui.variation_palette.reuse_region`. Needs a core "apply a stored variation to one region" service that does not exist yet; estimated over 3 hours on its own.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: Which step is "the arrangement step" in the full-song compose? → A: Any stage after the plan stage (foundation, rhythm section, orchestration); the review stage keeps its existing roll-back behaviour and is not changed.
- Q: What counts as a stage failure? → A: An error that ends the stage (the batch run or reading its merged draft fails); quarantined or conflicting windows inside a stage are not failures and keep today's counts.
- Q: Is the salvage choice stored with the run? → A: Yes, the report's JSON gains a `stage_failure` object only when salvage was on and a stage failed; without it the JSON bytes are unchanged.

### Session 2026-12-31 (checked against today's code while taking the feature over)

- Q: A stage writes its parts in several groups. What happens to the groups written before the one that failed? → A: They stay
  (they may have been paid for): their draft is named last, as unfinished, and it is the song the run ends with (FR-001).
- Q: How do the parts of the failed group read? → A: As failed, with the error, because they may have been sent; the parts after
  them as not asked for (FR-006).
- Q: Can a person switch this on? → A: `midigenesis_ws compose` and the song tool always set it; nobody has to ask for it.
  The way in is built in MG-3028, together with the cancel (ruling 580). The studio window has no compose of this kind.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed arrangement does not lose the plan (Priority: P1)

A musician runs the full-song compose. The plan step makes a valid song plan (the skeleton with sections and chords). A later step (rhythm section or orchestration) fails, for example a provider error or a damaged record. Today the run ends with an error and the musician is not told that the plan was kept. With this feature, the run reports the failure and names the kept plan: its draft branch and version, which plays and exports like any draft, so the musician can continue from it.

**Why this priority**: it is the core acceptance of this feature and the only one not needing the studio window.

**Independent Test**: run the offline compose with a planted failure in the orchestration stage and salvage turned on; the report names the failed stage and its error, the plan draft branch exists with its version unchanged, it exports to a standard MIDI file, and main is unchanged.

**Acceptance Scenarios**:

1. **Given** salvage is turned on and the orchestration stage fails, **When** the run ends, **Then** the report says the run stopped at "orchestration" with the error code and names the kept plan draft (branch and version) and every stage draft completed before the failure.
2. **Given** that kept plan draft, **When** it is exported, **Then** a standard MIDI file is produced that reads back with the same number of notes as the kept plan draft.
3. **Given** salvage is not turned on (the default for stored runs and existing callers), **When** a later stage fails, **Then** the run ends with the same error as before this feature.
4. **Given** the plan stage itself fails, **When** the run ends, **Then** the error is returned as before (there is nothing valid to keep).
5. **Given** a planted fault that discards the plan on failure, **When** the test runs, **Then** it fails.

### Edge Cases

- The failure happens in the second stage (rhythm section): the plan and the foundation drafts are named; nothing later.
- The time limit is reached: unchanged (the existing time-stop report already keeps merged windows).
- A mock provider run: labelled mock as today; never counts as a real model.
- A window refused by the budget is not a stage failure: it keeps today's counts (and the time-stop report); no resend happens (no automatic resend of uncertain requests).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With salvage on, a failure in any stage after the plan stage MUST end the run with a report (not an error) that names the failed stage, its error code and message, and the kept drafts (stage name, branch, version) in stage order. When the failed stage had written parts, its draft is the last one, marked unfinished, and it is the final draft.
- **FR-002**: The kept drafts MUST be the ones the run already stored; nothing is rewritten, merged or deleted, and main is unchanged.
- **FR-003**: With salvage off (default), behaviour MUST be exactly as before, so stored runs and existing callers replay unchanged.
- **FR-004**: A failure in the plan stage MUST stay an error in both modes.
- **FR-006**: After a stage failure the song is incomplete, never complete: the parts of the group that failed are listed as failed with the error code, the parts after it as not asked for, and no part is listed as written that the final draft doesn't hold.
- **FR-005**: No provider is called by the salvage itself and nothing is resent; tests use the offline engine or a planted loopback failure only.

### Key Entities

- **Stage failure**: stage name, error code, error message.
- **Kept draft**: stage name, draft branch, version.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted-failure run, 100% of drafts completed before the failure are named and exist byte-identically.
- **SC-002**: The kept plan exports to a standard MIDI file that reads back with the plan draft's note count.
- **SC-004**: After a failure in the middle of a stage, a part is listed as missing exactly when the final draft has no notes there.
- **SC-003**: With salvage off, the planted-failure run returns the same error code as before (0 behaviour changes).

## Assumptions

- Salvage is an option of the compose, off by default for other callers; the command and the song tool set it (MG-3028 FR-007).
- Parts B, C and D are open parts of this feature, not separate features (above).
- No metric registry rows and nothing the CHART reads.
