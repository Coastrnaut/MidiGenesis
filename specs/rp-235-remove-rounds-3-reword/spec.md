# Feature Specification: Remove rounds 3 - reword live text (RP-235)

**Feature Directory**: `specs/rp-235-remove-rounds-3-reword`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-235 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"). Predecessors RP-233 (inventory and allow-list) and RP-195 (its first wave). Engineering
counterpart B27 (round check, no MG id yet) and B29 (round names in scripts/experiments).

## Owner basis (verbatim, PM relay, 2026-12-10 EST)

- **O-18:14**: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we
  dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the
  refactor and simplification"
- **O-18:15**: "All live files; frozen kept (Rec.)"

## Context

RP-233 found 17,205 live round-word rows under docs/lab (outside docs/lab/engineering). RP-195 reworded the research
living docs that may be edited now (wave 1). The remaining live rows sit in files that other owners edit, that code reads,
or that are research Python. This feature plans and runs the remaining waves, each with its own record, until engineering's
B27 check finds zero live matches outside the RP-233 allow-list.

**Terms**: round word, live row, planning use, kept use and its reasons are as defined in
`specs/rp-195-living-doc-terminology-backlog/spec.md` (Terms). A **wave** is one group of files reworded together with
one record `docs/lab/research-review-audit/rp-235/wave-N-record.md`.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Which waves exist? → A: by owner and reader status of RP-189, using RP-233 live text rows at 23c675bff:
  W1 research living, no code readers (41 files, 784 rows; done as RP-195); W2 research files read by code (18 files,
  9,030 rows; needs the engineering reader change in the same gated change); W3 research data and generated files
  (35 files, 2,687 rows; most are frozen-adjacent data, each file decided by the allow-list); W4 research Python (27 files,
  2,282 rows; strings and comments only, outputs byte-identical, or retired by the C++ port); W5 engineering-owned docs/lab
  files (90 files, 2,367 rows; engineering's own change); W6 shared `docs/lab/README.md` (5 rows) and owner notes
  (1 file, 2 rows; owner's own words, never edited by research).
- Q: Are kept uses changed in later waves? → A: no; the same kept reasons apply in every wave, and words kept for a reason
  that the allow-list does not cover are reported to RP-233 for an allow-list entry, not reworded.
- Q: When does a wave run? → A: W1 now; W2 and W4 only with their engineering pair (B27/B29) in one gated change; W3 after
  RP-234 (paths); W5 by engineering; W6 needs the owner's or engineering's agreement.
- Q: How are Python outputs protected? → A: a Python wave changes only comments and strings that do not reach any output
  file, or it runs the script's fixtures before and after and requires byte-identical outputs.
- Q: What is this feature's status after tonight's run? → A: in progress: W1 done and recorded, W2-W6 planned; the ledger
  row stays pending until SC-004 holds. The research lead records progress; this run does not edit the ledger.
- Q: Who may run W6 (shared README, owner notes)? → A: the shared README only with engineering's agreement in its own
  change; owner notes never by research (owner's words).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - First wave done and recorded (Priority: P1)

The research lead sees which live research text was reworded tonight and why the rest stays.

**Independent Test**: `wave-1-record.md` exists, its changed-file lines match `git diff --numstat`, and it accounts for
every file of W1.

**Acceptance Scenarios**:

1. **Given** RP-195 is implemented, **When** the record is read, **Then** each W1 file is changed, unchanged with kept
   reasons, or skipped with a reason.

### User Story 2 - Remaining waves planned (Priority: P1)

The research lead and engineering can schedule each remaining wave with its owner, prerequisite and size.

**Independent Test**: the plan lists W2-W6 with file and row counts that add up, with W1, to the RP-233 live text rows.

**Acceptance Scenarios**:

1. **Given** the plan, **When** the wave rows are summed, **Then** they equal 17,157 live text rows (RP-233 live rows
   17,205 minus the 48 live path rows, which are RP-234's).
2. **Given** a wave that needs engineering, **When** the plan is read, **Then** the engineering item (B26, B27, B29) is named.

### User Story 3 - Zero live matches at the end (Priority: P2)

At the end of all waves, the B27 check finds no live round word outside the allow-list.

**Independent Test**: B27 run on docs/lab and research Python passes (after B27 exists).

### Edge Cases

- A file moves between waves (for example a released fixed-record): it is reworded in the next wave that may edit it.
- A file is renamed by RP-234 between waves: its record uses the new path and names the old one.
- A frozen file has a live row by mistake: reported to RP-233 for the allow-list, not reworded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each wave MUST follow RP-195's rules: planning uses only, line counts kept, every date, id, hash, path and
  quotation unchanged, every changed file logged with line counts.
- **FR-002**: Each wave MUST have its own record under `docs/lab/research-review-audit/rp-235/`.
- **FR-003**: No frozen, registered, hash-pinned, parked or dated record MUST change in any wave.
- **FR-004**: Research Python waves MUST give byte-identical outputs on the script fixtures.
- **FR-005**: Waves that touch files read by code MUST land in one gated change with the paired engineering item.
- **FR-006**: The plan MUST give owner, prerequisite, file count and row count per wave.
- **FR-007**: All text MUST be plain English; no pattern syntax is needed to read or rerun any step.

### Key Entities

- **Wave**: id, file group, owner, prerequisite, files, rows, record path, status.

## Success Criteria *(mandatory)*

- **SC-001**: W1 record complete (100% of W1 files accounted for).
- **SC-002**: The wave plan accounts for 100% of RP-233 live text rows.
- **SC-003**: 0 frozen-record diffs across all waves.
- **SC-004**: At the end, 0 live matches outside the allow-list (B27).

## Assumptions

- RP-233 counts at 23c675bff are the baseline; each wave recounts its files on the day it runs.
- Engineering creates B27 and B29 MG ids; until then W2, W4 and W5 wait.
- The research lead commits; this feature does not.
