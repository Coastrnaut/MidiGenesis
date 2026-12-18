# Feature Specification: E43 validity_levels.json new fixture version after MG-1253

**Feature Branch**: `feat/mg-3586-e43-fixture-v2`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3586 (research ruling 253). The new version landed in 3d9cdfea9 (merged in 8aa484d88). Acceptance: the new fixture version is registered beside the old hash, which stays in the manifest.

## Background

E43's real capture `tests/evidence/entries/e43/real/validity_levels.json` (the output of `studio validity levels` on the pop development song, seed 11, construct repetition) is pinned by `manifest.json` in the same folder. MG-1253 added one metric, so the capture was re-versioned: the manifest now pins the new file and keeps the old file's hash under `superseded`, with the reason and "until MG-3586". Research ruled that only MG-1253's three changes may differ. Nothing holds those facts yet, so a later edit could drop the old hash or slip a changed number into the fixture unnoticed.

## Clarifications

### Session 2026-12-18

Autonomous run: recommended defaults taken and recorded.

- Q: Should the check take the old version from a fixed commit (3c7357583) or search the history for the last commit before the new version? → A: The fixed commit 3c7357583, the first parent of the merge that landed the new version.
- Q: Should the check fail or skip when that commit is not in the clone? → A: Fail with "history missing".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The new version is registered beside the old one (Priority: P1)

A researcher reproducing E43 needs the manifest to name the current file and keep the old file's hash with its reason.

**Independent Test**: read the manifest and the fixture.

**Acceptance Scenarios**:

1. **Given** the committed folder, **When** the check runs, **Then** the manifest's pinned digest equals the fixture's committed-bytes digest (f4dac7d8...).
2. **Given** the manifest, **When** the check runs, **Then** its superseded list for the fixture holds the old digest (23440ee8...) with "until" MG-3586 and a non-empty reason.
3. **Given** the history, **When** the check runs, **Then** the fixture as it was just before the new version (at 3c7357583) has exactly the old digest, so the kept hash names a real file.

---

### User Story 2 - No published number moved (Priority: P1)

Research needs proof that the new version differs from the old only by MG-1253's three changes.

**Independent Test**: undo the three changes on the new version and compare with the old version as data.

**Acceptance Scenarios**:

1. **Given** the new and old versions, **When** the check removes the new column (the last column name, the last value of every piece and the new metric's per-level list) and restores the registry size (132) and relation declarations digest (dbace90d...), **Then** the result equals the old version as JSON data.
2. **Given** the new version, **When** the check runs, **Then** the new column is `form.section_exact_repeat_share` and its value is 0.0 at every level.

### Edge Cases

- Windows checkouts write CRLF; digests are taken on LF content, equal to the committed bytes.
- A clone without 3c7357583 fails with "history missing" (CI clones full history).
- A change to any other value (a float, a key, a level) makes User Story 2 fail.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A check MUST fail unless the manifest's pinned digest for `validity_levels.json` equals the fixture's LF-content digest.
- **FR-002**: The check MUST fail unless the manifest's superseded list for `validity_levels.json` has an entry with digest 23440ee8c0d20968ae0f85241e9766621d96bc19cca2afc7518f06d495e0091e, "until" MG-3586 and a non-empty reason.
- **FR-003**: The check MUST fail unless the fixture at the fixed commit 3c7357583 has that digest; a clone without that commit fails with "history missing".
- **FR-004**: The check MUST fail unless the new version, with MG-1253's three changes undone, equals the old version as JSON data, and the added column is `form.section_exact_repeat_share` with 0.0 at every level.
- **FR-005**: The check MUST NOT change the fixture or the manifest.
- **FR-006**: Planted copies (a manifest pinning another digest, a manifest without the old hash, a wrong commit for the old version, a new version with one changed float) MUST each make the check fail with its field named.

### Key Entities

- **Fixture**: E43's real `validity_levels.json` capture.
- **Manifest**: the folder's `manifest.json` (`mg.entry.capture/1`), with `files` and `superseded`.

## Success Criteria *(mandatory)*

- **SC-001**: On the committed repository the check passes, with 0 bytes of the fixture or manifest changed.
- **SC-002**: 4 of 4 planted faults fail with the field named.
- **SC-003**: 0 numbers outside MG-1253's three changes differ between the old and new versions.

## Assumptions

- "Registered beside the old hash" means the manifest's `superseded` entry, the form the folder already uses.
- The comparison is exact (JSON data equality), not a tolerance; research ruled 0 float changes.
- The check runs as a product evidence test, judged by its exit code.
