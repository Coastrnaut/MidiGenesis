# Feature Specification: MG-455 Proposal detail

**Feature Branch**: `455-mg-455-proposal-detail`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-455 Proposal detail: Show rationale, provider/model, role, diff, metrics and exact changed region. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No raw chain-of-thought claim; actual result provenance. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-454. Stored candidates already record role, provider profile, model
label, mock flag, base and candidate versions, the exact note patch and symbolic measures; provider exchanges are
audited without transcripts. What is missing is one detail view of a proposal, and a durable place for the short
summary and bar-linked findings that came with a validated result (today they are checked and then dropped). This
feature adds the proposal detail and a candidate rationale record. Everything shown comes from stored records; the
summary is shown as what the result said about itself, never as the model's reasoning, and the detail never reads raw
provider text or transcripts.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Where does the "rationale" come from? → A: Only from the summary and findings that passed result validation (the structured output's own summary) or a native engine's description; it is recorded once per candidate as a separate durable record. Raw provider responses and transcripts are never read.
- Q: How is the summary labelled? → A: Heading "Summary supplied with the result", followed by a note that it is the result's own statement and not the model's internal reasoning; when absent: "No summary was recorded with this result."
- Q: How is the source named? → A: "scripted test result (mock), not a real model" when the record's mock flag is set; "native algorithms (offline)" for the offline profile; otherwise "provider profile <id>, model label <label>" exactly as recorded.
- Q: What is the "exact changed region"? → A: First changed tick to last changed tick (old and new positions of every changed note), the bars containing them, the tracks touched, and the stored footprint.
- Q: Which audit rows belong to a proposal? → A: Provider audit rows linked to a stored blob of the result (candidate record, patch or candidate version content); shown without request text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Understand one proposal (Priority: P1)

From the inbox the musician opens a proposal and sees: which role produced it, through which provider profile and
model label (or "scripted test result (mock)" / "native algorithms (offline)"), against which song version, every
changed note (added, removed, modified with before -> after) with bar and beat, the exact changed region (bars, ticks,
tracks), the symbolic measures before and after, and any provider request linked to it.

**Why this priority**: Acceptance - actual result provenance.

**Independent Test**: For a fixture candidate, every field equals the stored records and a hand-computed oracle (one
added Bass note at bar 1 beat 3, ticks 960-1440); viewing stores nothing.

### User Story 2 - The result's own summary, honestly labelled (Priority: P1)

If the result came with a summary and findings, they are shown under "Summary supplied with the result" with a note that
this is the result's own statement and not the model's internal reasoning. Without one, the detail says "No summary
was recorded with this result."

**Why this priority**: Acceptance - no raw chain-of-thought claim.

**Independent Test**: Detail text never contains reasoning claims (chain of thought, thinking, thought process);
recorded summaries are validated, stored once and refused when a different one is recorded for the same candidate.

### User Story 3 - Stale and corrected proposals (Priority: P2)

When the song changed after the proposal was prepared, the detail says it can no longer be approved as is.

### Edge Cases

- Unknown candidate: an error naming the problem; no partial detail.
- Unknown measure values stay "unknown" (never zero).
- Read-only workspaces: viewing works, recording a summary is refused.
- A candidate with no note change: "no notes changed".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The detail MUST show role (and role title), provider profile, model label, mock flag and a plain source label, base and candidate versions, draft branch and creation time, all from the stored candidate record.
- **FR-002**: The detail MUST list every changed note by stable id with kind, track, bar, beat and before/after values.
- **FR-003**: The detail MUST state the exact changed region: first and last tick, bars and tracks, plus the stored footprint.
- **FR-004**: The detail MUST show base and candidate symbolic measures, keeping unknown values unknown, labelled as estimates.
- **FR-005**: The detail MUST list provider audit rows linked to the candidate's stored result without request text.
- **FR-006**: A summary and findings that came with a result MAY be recorded once per candidate (validated text; idempotent; a different second summary refused) and MUST be shown under "Summary supplied with the result" with the disclaimer; otherwise "No summary was recorded with this result."
- **FR-007**: No text of the detail may present the summary as the model's reasoning, chain of thought or thinking.
- **FR-008**: The detail MUST report a stale base.
- **FR-009**: The detail panel MUST be keyboard reachable with spoken names, tables with headings, and the full detail as text.

### Non-functional Requirements

- **NFR-001**: Viewing stores nothing and contacts no provider; core part has no Qt and no network.
- **NFR-002**: Rationale records contain no credentials, paths or raw provider responses.

### Non-goals

- Audio audition and synchronized rolls (MG-497..), editing the proposal (MG-456), showing transcripts (MG-491/492 controls).

### Key Entities

- **Proposal detail**: provenance, changes, region, measures, audit lines, rationale.
- **Candidate rationale**: candidate, source (result or native engine), summary, findings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of detail fields equal the stored records for the fixture candidates.
- **SC-002**: 0 occurrences of reasoning claims in the detail texts of the fixtures.
- **SC-003**: Viewing creates 0 records; recording the same summary twice creates 1 record.
- **SC-004**: Every detail control is reachable by keyboard and has a spoken name.

## Assumptions

- Provider audit rows are linked to a stored blob of the result (candidate record, patch or version content); the detail
  looks them up by those hashes.
- Candidate storage (MG-363) and audit persistence (MG-490) are unchanged; their tests remain the regression proof.
- The detail panel is standalone; the Studio 2.0 shell and the inbox open it later.
