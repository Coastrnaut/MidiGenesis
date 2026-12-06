# Feature Specification: Operator transcript records a dirty source tree instead of failing

**Feature Branch**: `feat/mg-887-893-amend1206b` (group branch, slot 2)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-888 (engineering amendment followups1206b; no research id). MG-737 finding: the build stamps its source
commit as `<sha>-dirty` when it is configured on a tree with uncommitted changes, and the operator transcript checks
then fail (the transcript tests on a dirty configure), so a dirty build cannot be told apart from a broken transcript.
Dependencies MG-737, MG-729, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Should the dirty state be a separate field or only the `-dirty` suffix of the commit? → A: Both: the commit keeps
  the suffix exactly as the build reports it, and a separate `source_dirty` field (true, false or null) states the
  state explicitly (autonomous default: explicit and never lossy).
- Q: Is `source_dirty` required by the transcript schema? → A: No, optional in the schema so transcripts recorded
  before this feature still verify; the wrapper always writes it from now on (FR-001) and the new test checks it.
- Q: How does a replay compare a dirty build? → A: Unchanged (MG-740): the full source commit value is compared, so a
  clean and a dirty build of the same commit differ; `source_dirty` is not added to the compared build fields because
  the suffix already carries the same information.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Record a session with a build configured on a dirty tree (Priority: P1)

An engineer or agent runs the operator wrapper (`op studio`, `op plan`, `op run`) with binaries whose build was
configured while the source tree had uncommitted changes. The session is recorded, verifies, and says plainly that the
build came from a dirty tree.

**Why this priority**: today the transcript of such a session fails its own schema check, and the transcript tests fail
on every developer slot that configures before committing, which hides real transcript defects.

**Independent Test**: `governance.r6_operator_transcript_dirty`.

**Acceptance Scenarios**:

1. **Given** a recorded session whose build header names a source commit with the dirty suffix, **When** the
   transcript is verified with the chain and schema checks, **Then** it verifies and its header records the dirty state
   explicitly.
2. **Given** a recorded session from a build configured on a clean tree, **When** it is verified, **Then** it verifies
   and its header records the clean state.
3. **Given** a header whose source commit is neither a commit id, a commit id with the dirty suffix, nor absent,
   **When** the transcript is verified with the schema check, **Then** the schema check fails naming the field.

---

### User Story 2 - Transcript tests pass on clean and dirty configures (Priority: P1)

The existing transcript tests (schema, chain, redaction) pass whatever the state of the tree the test build was
configured on.

**Why this priority**: the tests guard the transcript, not the developer's working tree.

**Independent Test**: `governance.r6_operator_transcript_schema`, `governance.r6_operator_transcript_chain`,
`governance.r6_operator_transcript_redaction`, plus the dirty case planted in `governance.r6_operator_transcript_dirty`
(the test plants the dirty value itself; it never depends on the real tree being dirty or clean).

**Acceptance Scenarios**:

1. **Given** a clean configure, **When** the four tests run, **Then** they pass.
2. **Given** a dirty configure, **When** the four tests run, **Then** they pass and the recorded header says dirty.

### Edge Cases

- A build whose source commit is `unknown` (no git or not a checkout): recorded as an unknown commit (null) with the
  dirty state unknown (null), never as clean.
- A replay on a dirty build: the build comparison of MG-740 still compares the full recorded value, so a clean and a
  dirty build of the same commit are reported as a build difference, not hidden.
- Transcripts recorded before this feature (no dirty field): they still verify (the field is optional in the schema).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The wrapper MUST record, for every program in the header's build block, an explicit dirty state:
  `source_dirty` true when the build's source commit carries the dirty suffix, false when it is a plain commit id, null
  when the commit is unknown.
- **FR-002**: The wrapper MUST keep the build's source commit value as the build reports it (commit id, or commit id
  with the `-dirty` suffix); an `unknown` commit is recorded as null.
- **FR-003**: The transcript schema MUST accept a source commit with the `-dirty` suffix and the optional
  `source_dirty` field (true, false or null), and MUST still refuse any other source commit form.
- **FR-004**: The operator guide (op-cli.md) MUST document the dirty suffix and the `source_dirty` field.
- **FR-005**: A new test MUST plant a dirty build value and check FR-001..FR-003 without depending on the state of the
  real working tree; the existing transcript tests MUST pass on a clean and on a dirty configure.
- **FR-006**: A dirty state MUST never be hidden or dropped: no normalisation of the dirty suffix away, no silent
  defaulting of the dirty state to false.

### Key Entities

- **Build block of the transcript header**: per program the version hash, source commit, build type, compiler, preset,
  binary hash (information) and now the dirty state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 transcript tests (schema, chain, redaction, dirty) pass on a clean configure and on a dirty one.
- **SC-002**: 100% of recorded headers state the dirty state of each program (true, false or null).
- **SC-003**: 0 transcripts recorded before this feature stop verifying.

## Assumptions

- The build's own source commit stamp (MG-645) is unchanged; this feature only records and documents it.
- The MG-740 replay build comparison keeps comparing the full source commit value.
- Offline: the change touches only recording, schema and tests; no provider is contacted and no budget is used.
