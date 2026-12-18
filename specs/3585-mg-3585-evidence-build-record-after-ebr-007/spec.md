# Feature Specification: Evidence-build record for build inputs changed after EBR-007

**Feature Branch**: `feat/mg-3585-evidence-build-record`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3585 (research ruling 252). The record was made in f52ec5600: `docs/lab/engineering/rounds/round6/evidence-build-MG-3585.json`, built at 2966226db, "recorded, not live". Acceptance: the record matches the build inputs of its build and EBR-007 is byte-unchanged.

## Background

EBR-007 is the finding that build inputs changed after the MG-769 evidence build was recorded. The MG-769 record (`docs/lab/engineering/rounds/round6/evidence-build.json`, made on 3190b5597) is frozen. MG-3585 adds a new record beside it for a build at 2966226db; the MG-769 record stays what the live check reads, and the gates run under the owner's EBR-007 waiver until the owner moves the check out of the gate. The record already exists; nothing held it to its acceptance until now, so a later edit to either file could pass unnoticed.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run).

- Q: Where does the check run? → A: As a product evidence test (judged by its exit code), so the gate and every CI run hold it.
- Q: Is a missing source commit a pass or a fail? → A: A fail ("history missing"); a check that cannot run must not look green.
- Q: Does the check require the `checked` list? → A: No; the record is held, and filling the list is part of making it live (owner and research).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The frozen MG-769 record cannot change silently (Priority: P1)

A reviewer relying on the MG-769 evidence build needs proof that its record is the bytes that were frozen.

**Independent Test**: the check compares the MG-769 record's content digest with the digest the MG-3585 record names.

**Acceptance Scenarios**:

1. **Given** the repository as committed, **When** the check runs, **Then** the MG-769 record's digest (line endings normalised to LF, as committed) equals the digest in the MG-3585 record's `supersedes` entry, and the check passes.
2. **Given** a copy of the MG-769 record with one byte changed (planted), **When** the check runs on it, **Then** it fails and names the file.

---

### User Story 2 - The new record describes its own build (Priority: P1)

A reviewer needs the MG-3585 record's build-input facts to match the source tree it names.

**Independent Test**: the check reads the record and the repository at the record's source commit.

**Acceptance Scenarios**:

1. **Given** the record, **When** the check runs, **Then** its source commit is a full commit id in the history of the checked revision, its schema is the evidence-build schema, it names exactly the three configurations (release, core-release, fp-fast-probe) with build type Release, and it says it is not live.
2. **Given** the record, **When** the check runs, **Then** the fixture manifest and the sealed holdout hash file digests it records equal the digests of those files at the record's source commit.
3. **Given** a planted copy whose fixture digest, source commit, configuration set or supersedes digest is wrong, **When** the check runs on it, **Then** it fails with the field named.

### Edge Cases

- A clone without the record's source commit: the check fails with "history missing" rather than passing (CI clones full history).
- Windows checkouts convert line endings; the digest of the MG-769 record is taken on LF content, which equals the committed bytes.
- The record's `checked` list is empty because it is a held rehearsal record; the check does not require it (see Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A check MUST fail unless the MG-769 record's LF content digest equals the MG-3585 record's `supersedes.sha256`, and `supersedes.path` names that file.
- **FR-002**: The check MUST fail unless the MG-3585 record has the evidence-build schema, a full 40-hex source commit that is an ancestor of (or equal to) the checked revision, feature MG-3585, exactly the configurations release, core-release and fp-fast-probe each with build type Release, and a held status saying it is not live.
- **FR-003**: The check MUST fail unless the recorded digests of the fixture manifest and the sealed holdout hash file equal the digests of those files at the record's source commit.
- **FR-004**: The check MUST NOT change either record, the waiver or the live evidence-build check, and MUST NOT read the holdout set itself (only the committed hash file the record names).
- **FR-005**: Planted copies (one changed MG-769 byte, a wrong fixture digest, a wrong source commit, a missing configuration) MUST each make the check fail.

### Key Entities

- **MG-769 record (EBR-007's baseline)**: the frozen evidence-build record; never edited.
- **MG-3585 record**: the new record for the build at 2966226db, held (not live).

## Success Criteria *(mandatory)*

- **SC-001**: On the committed repository the check passes; 0 bytes of either record change.
- **SC-002**: Each of the 4 planted faults makes the check fail with the field named (4 of 4).
- **SC-003**: The check finishes in under 30 seconds on the gate machine.

## Assumptions

- "Matches the build inputs of its build" means the record's recorded input facts (source commit, fixture and holdout hash digests, configuration set) agree with the tree at its source commit; rebuilding the binaries is not needed (binary digests are informational by the record's own note).
- The record's empty `checked` list and its live replacement of the MG-769 record are out of scope: making it live is the owner's step ("move it out of the gate after tonight") and research owns its contents. No research number changes.
- The check runs in CI with full history (`fetch-depth: 0`) and in the product gate as an evidence test.
