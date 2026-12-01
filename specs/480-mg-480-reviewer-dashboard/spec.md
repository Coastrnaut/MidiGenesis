# Feature Specification: MG-480 Reviewer dashboard

**Feature Branch**: `480-mg-480-reviewer-dashboard`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-480 Reviewer dashboard: Show review coverage and unresolved findings, not taste certainty. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Counts and status traceable to measured findings. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-479. The studio can already measure the song with the independent
critic (MG-216: registered symbolic metrics localized to bars, tracks and phrases; every deviation is a finding with
its bars, track, measured value, typical value and deviation; metrics that cannot be computed are reported as
unknown), it stores the rounds of the durable critique loop (MG-374: each round cites a measured finding, kept or
rolled back), and durable sessions hold review tasks (MG-358 review kind) with their states and base versions. This
feature adds a read-only reviewer dashboard for one song version (a branch head): which sections were reviewed at this
version, at an older version, or not at all; the findings measured now (unresolved), the findings cited by earlier
kept critique rounds that are no longer measured (no longer flagged), the metrics that could not be measured; and
counts, each of which lists exactly the findings or tasks behind it. It never shows a quality score, a percentage of
"goodness", a taste judgement or a listening claim. Nothing is written or sent.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which version is measured? → A: The head of a branch the person chooses (default main); one version at a time.
- Q: Which critic settings? → A: The independent critic's default metric set and threshold (the same as the durable critique loop's default), with no intent constraints; the settings are shown.
- Q: How are critique rounds matched to current findings? → A: By metric, kind, track and first bar of the cited finding; a kept round whose cited finding has no match at this version counts as "no longer flagged".
- Q: Which review tasks count? → A: Tasks of kind review in every session on that branch; status per section is the best of: succeeded at this version > succeeded at an older version > running/waiting/queued/ready (pending) > failed/cancelled/interrupted/uncertain > none.
- Q: Is anything persisted? → A: No; the dashboard is recomputed on open and Refresh.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What is still flagged, and where (Priority: P1)

The musician opens the dashboard for the main branch and reads: "7 unresolved measured findings (symbolic
measurements, not a judgement of quality or taste)", grouped by section, each with metric, bars, track, measured and
typical value and deviation; and "3 metrics could not be measured" with the reasons.

**Why this priority**: Core - unresolved findings, traceable to measurements.

**Independent Test**: Every listed unresolved finding is reproduced by measuring the version again (citation check);
each count equals the length of the list it summarizes; unknown metrics are listed, never counted as zero or as findings.

**Acceptance Scenarios**:

1. **Given** a version with flagged bass density in bars 5-8, **Then** that finding is listed under its section with its measured value and deviation.
2. **Given** a metric that cannot be measured on this version, **Then** it is listed as not measured with its reason.

---

### User Story 2 - Review coverage (Priority: P1)

The musician sees per section whether a review task succeeded at this exact version ("reviewed at this version"), at
an earlier version ("reviewed at an older version - the song changed since"), is pending or failed, or none exists
("not reviewed"), each naming the tasks.

**Why this priority**: Core - review coverage.

**Independent Test**: With review tasks in different states and base versions, the coverage per section equals an
oracle from the durable task records.

---

### User Story 3 - What earlier critique resolved (Priority: P2)

Findings cited by kept rounds of a durable critique loop that are no longer measured at this version are listed as "no
longer flagged at this version", with the round that targeted them; findings still measured stay unresolved even if a
round targeted them.

**Independent Test**: A kept round's cited finding absent from the current measurement is listed as no longer flagged;
one still present is listed as unresolved with a note of the round.

---

### User Story 4 - Accessible and honest (Priority: P2)

The dashboard is a read-only panel: sections, findings and coverage as text rows, keyboard navigation, Refresh, the
measurement basis sentence always visible, no colour-only status.

### Edge Cases

- Empty song or a version with no notes: the critic reports that nothing can be measured; counts are 0 with that reason.
- No sessions or no review tasks: every section is "not reviewed".
- A section-less song: one "whole song" row.
- Findings covering bars of two sections are listed under each section they touch (and counted once in the total).
- Damaged critique records are reported in notes and ignored.
- Read-only workspace: the dashboard works the same way (nothing is written).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST measure the chosen version with the independent critic (offline, deterministic) and list
  every finding as unresolved with metric, kind, bars, track, measured value, typical value, deviation and the section(s)
  it touches.
- **FR-002**: The system MUST list metrics that could not be measured, with reasons, separately from findings.
- **FR-003**: The system MUST compute review coverage per section (and the whole song) from durable review tasks:
  reviewed at this version, reviewed at an older version, in progress/pending, failed or cancelled, not reviewed; each
  naming its tasks.
- **FR-004**: The system MUST list findings cited by kept durable critique rounds that are not measured at this version
  as "no longer flagged", and mark unresolved findings that a kept round targeted.
- **FR-005**: Every count MUST be derived from and equal to the size of the list of finding or task ids it summarizes.
- **FR-006**: Every view MUST carry the measurement basis ("symbolic measurements of registered metrics; not a judgement
  of musical quality or taste") and MUST NOT present a score, grade, percentage of quality or listening claim.
- **FR-007**: Building the dashboard MUST NOT write any record or contact any provider.
- **FR-008**: The panel MUST be keyboard operable with accessible names, text rows and Refresh.

### Non-functional Requirements

- **NFR-001**: Qt-free core; deterministic for a given version.

### Non-goals

- Running critique loops or review tasks (MG-374, sessions), resolving findings, human listening or rating.

### Key Entities

- **Measured finding**: id, metric, kind, bars, track, value, typical, deviation, sections, targeted-by round.
- **Coverage row**: section, bars, status, task ids.
- **Dashboard**: version, findings unresolved, no longer flagged, not measured metrics, coverage, counts, basis, notes.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of unresolved findings are reproduced by re-measuring the version (0 citation mismatches).
- **SC-002**: 100% of counts equal the size of their listed ids.
- **SC-003**: Coverage equals the oracle for every section in the test fixture (0 differences).
- **SC-004**: 0 records written and 0 provider attempts while building or showing the dashboard; 0 occurrences of score or taste wording.

## Assumptions

- "Section" means a section of the song at the version measured; findings map to sections by bar overlap.
- A review task covers the sections its region overlaps; "this version" means its base revision equals the branch head.
- Stated findings that came with provider results (MG-455 rationale) are not measured and are out of scope here.
