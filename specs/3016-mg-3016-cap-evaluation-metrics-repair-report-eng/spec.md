# Feature Specification: MG-3016 Each album repair names what it repaired and shows the score before and after

**Feature Branch**: `feat/spec-ahead-5`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3016 (capability evaluation-metrics, repair report), AC-1: "repair named with previous and final score difference"; a planted run where that does not hold must be rejected (review ask CX012-0095).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Where does the plain name of a fault come from? → A: From the frozen failure taxonomy (mg-763/1): each album code already has a one-line meaning there, so no new wording is invented and the name cannot drift from the code.
- Q: What does a score look like in the result? → A: Two whole numbers, satisfied album checks and located faults, as `score_before`, `score_after` and `score_difference` (after minus before for each number); absent when there is no candidate.
- Q: Which readers show the new fields? → A: The album run result (`studio auto album` output). The decision log's `album_repair` steps are not changed (they already hold `satisfied_before` and `satisfied_after`), so record chains and hashes stay the same.
- Q: How is the kept score shown? → A: `kept` is "after" for an accepted repair and "before" for every rejected one with a candidate; absent without a candidate.
- Q: Where is it proved that a person gets the fields? → A: In the answer of the real command: `cli.r6_auto_album` reads the name, the kept score and a better album from `studio auto album` (added 2026-12-31).
- Q: Does the output schema of the album command need updating? → A: Yes: the `repairs` item description in the command's output schema names the new keys; the schema id stays `mg.auto.album_run/1` because keys are only added.

## Background

The autonomous album run (`studio auto album`, result `mg.auto.album_run/1`) repairs one track per pass and lists each repair in `repairs` with its pass, track, fault code, branch, whether it was accepted and why. The album score it uses to decide (how many album checks are satisfied, and on a tie how many faults are left) is written only into the decision log, not into the result a person reads. So a reader of the result sees "accepted" without seeing what was repaired in words or by how much the score moved.

The ledger text is short. This spec takes its smallest testable reading: every entry of the album run's `repairs` list names the repaired fault in plain words and gives the album score before the repair, the score after it, and the difference. Other "repair" reports (the song loop's located repair, the chart repair loop, the plan repair report) already carry their own before and after values or have no score, and are not changed here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a repair did to the album score (Priority: P1)

A person reading an album run's result sees for each repair the fault it targeted, by code and by name, the album score before and after (satisfied checks and faults left) and the difference.

**Why this priority**: it is the whole ask; without it "accepted" cannot be checked.

**Independent Test**: the existing planted albums of the album locality test: the seam album whose scripted t2 repair clears the relation fault (accepted), the held-break album (held_broken) and the seam album with t1 and t2 locked (lock).

**Acceptance Scenarios**:

1. **Given** the planted album whose pass-1 repair of track 2 clears the relation fault, **When** the run ends, **Then** the repair entry names "auto.album.relation" with its plain name, shows the satisfied checks and faults before and after, and a difference with more satisfied checks or fewer faults.
2. **Given** the planted album whose repair breaks a held check, **When** the run ends, **Then** the entry is `held_broken`, shows the before and after scores as measured (the after score is the one of the rejected candidate), and the difference as measured, even if it is not an improvement.
3. **Given** the planted seam album with tracks t1 and t2 locked (the existing locks case, reason `lock`), **When** the run ends, **Then** the entry shows the score before, no score after (nothing was tried) and no difference, with the reason as today.

---

### Edge Cases

- A rejected repair (`not_better`, `held_broken`): the after score is the candidate's, and the album keeps the before score; the entry says "kept: before" so the reader knows which score the album continues with. An accepted one says "kept: after".
- A repair whose song loop realised nothing (`not_better` with no candidate): no after score, reason as today.
- A stored album run result written before this feature (decision log records and earlier results): read as before; the new fields are absent and readers treat absent as "not recorded".
- The decision log records (`album_repair` and `album_stop` steps) keep their content exactly as today, so record chains and their hashes do not change; `auto log --album-run N` therefore shows the records as before, and the new fields appear in the album run result only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every entry of the album run's `repairs` MUST carry the fault's plain name next to its code: the code's meaning from the frozen failure taxonomy (mg-763/1). An entry with no located fault carries no name; its code stays empty as today.
- **FR-002**: Every entry MUST carry the score before the repair: the number of satisfied album checks and the number of located faults.
- **FR-003**: A candidate is a song the repaired track's song loop realised and the album checks then measured (reasons accepted, held_broken, and not_better with a realised song); a locked target, a pass with nothing repairable and a loop that realised nothing have no candidate. An entry with a candidate MUST carry the score after (satisfied checks and faults of the candidate) and the difference (after minus before, for both numbers); an entry without a candidate MUST carry neither.
- **FR-004**: Every entry with a candidate MUST say which score the album keeps ("before" or "after"), consistent with its reason (after only for `accepted`).
- **FR-005**: The decision log records, the repair decisions themselves, the album outcome and every existing field of the result MUST stay as they are; stored runs MUST read unchanged.
- **FR-006**: The feature's test MUST reject three planted wrong entries, each made from a real entry by one edit: the name removed while the code is set; `score_difference.satisfied` changed by one; `kept` set to "after" on the held_broken entry.
- **FR-007**: Runs stay offline or on the mock provider as today: no provider call and no spend in the tests.

### Key Entities

- **Album score**: satisfied album checks and located faults; more satisfied is better, on a tie fewer faults.
- **Repair entry**: pass, track, code, name, before, after, difference, kept, accepted, reason, branch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted albums of the scenarios, every entry's `score_before.satisfied` (and, for entries with a candidate, `score_after.satisfied`) equal `satisfied_before` and `satisfied_after` of the matching decision log `album_repair` step; `score_before.faults` equals the fault count of the latest album check record before that pass; for the accepted entry `score_after.faults` equals the fault count of the album check record written after it; every difference equals after minus before.
- **SC-002**: Each planted wrong result of FR-006 is rejected: 3 of 3.
- **SC-003**: The existing album loop and locality tests pass without changes to their expectations, and the record steps of a rerun stay byte-identical.

## Assumptions

- The reading of "repair report" as the album run's repairs list is the smallest one that has a score to compare; it is stated in the Background and the report names it.
- The plain names are the meanings the frozen failure taxonomy already gives each album code.
- The score is the album loop's own decision score, not a metric; no metric, registry row or CHART reading changes.
- Dependencies: the album loop of MG-768 and its locality tests (MG-768, MG-1111), on main.

## Notes

- Size: about 1.5-2 hours. No split.
- No ruling needed.
