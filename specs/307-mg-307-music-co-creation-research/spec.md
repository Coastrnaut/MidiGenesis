# Feature Specification: MG-307 Music co-creation research

**Feature Branch**: `307-mg-307-music-co-creation-research`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-307 Music co-creation research: Review primary studies on musician agency, iterative generation, and audition. At least 5 primary studies summarized with limits and design implications."

## Clarifications

### Session 2026-11-30

Answered autonomously with documented, reversible defaults; no owner approval implied.

- Q: How many studies must be read at full-text level? → A: At least two; the rest may be abstract-level if declared, and their rows restrict claims to the abstract.
- Q: Which synthesis themes are required? → A: Four minimum: agency and control (scoped steering), iterative generation and curation, audition and comparison, ownership and provenance; each cites at least two studies.
- Q: Must sample sizes be numeric? → A: The Sample cell states the number and population when seen; otherwise "not stated in verified text" (with any snippet-only figure marked unverified).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Composer-workspace designer grounds decisions in studies (Priority: P1)

The designer of the AI composer workspace, candidate comparison and audition features reads a table of primary
human-AI music co-creation studies (method, sample, verification level, findings, limits, design implications and
owning features) and a synthesis of what the studies jointly suggest.

**Why this priority**: The AutoCreator requires at least five primary co-creation studies to justify agency,
iterative generation and audition decisions.

**Independent Test**: The study table has at least five rows, each with all fields filled and at least one owning
feature.

**Acceptance Scenarios**:

1. **Given** the note, **When** the designer looks for evidence about steering versus random sampling, **Then** the
   relevant studies, their samples and limits are listed with the derived MidiGenesis implication.

### User Story 2 - Reviewer checks primacy and verification (Priority: P2)

The reviewer confirms each study is primary (reports its own data), that the verification level (full text or
abstract) is stated per study, and that details not seen are marked unverified rather than asserted.

**Independent Test**: The checker fails if a study lacks verification level, method, sample, limits or
implications, or if fewer than five are primary.

### User Story 3 - No borrowed evidence (Priority: P3)

The note states that these studies concern other tools and participants and are not evidence about MidiGenesis
users; the checker rejects observed-user wording.

### Edge Cases

- Only the abstract was readable: findings limited to the abstract and the row says so.
- Sample size not stated in what was read: write "not stated in verified text"; never infer.
- Preprint versus published version may differ: record which was read.
- A study concerns novices or video creators rather than composers: limits state the population mismatch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The note MUST contain a study table with at least five primary studies, each with source ID, method,
  sample, verification level, key findings, limits, design implications and owning features (MG-302..MG-581).
- **FR-002**: Each study's verification level MUST match the register entry.
- **FR-003**: Unverified details MUST be labelled "unverified".
- **FR-004**: The note MUST include a cross-study synthesis mapping themes (agency/control, iterative generation and
  curation, audition/comparison, provenance/ownership) to decisions.
- **FR-005**: Sources S326-S332 MUST be registered with Round 3 fields plus sample.
- **FR-007**: At least two studies MUST be verified at full-text level.
- **FR-006**: Common rules (sections, evidence marker, no observed-user wording).

### Key Entities

- **Study row**: source, method, sample, verification, findings, limits, implications, features.
- **Synthesis theme**: theme, supporting studies, decision, features.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 5 primary studies (target 7) with all fields filled.
- **SC-002**: 100% of rows state a verification level equal to the register's.
- **SC-003**: At least 4 synthesis themes, each supported by at least 2 studies.
- **SC-004**: Negative self-test detects a removed study (below 5), a missing limit, a verification mismatch and a
  synthesis theme with only one study.

## Assumptions

- Primary means peer-reviewed or archival proceedings paper reporting its own data; surveys and position papers are
  excluded.
- Abstract-level verification is acceptable when declared; claims stay within the abstract.
- No participant study is run by MidiGenesis (owner decision).
