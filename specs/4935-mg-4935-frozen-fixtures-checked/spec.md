# Feature Specification: The frozen fixture files are checked in every gate (MG-4935)

**Feature Branch**: `feat/mg-4935-frozen-fixtures-checked`

**Created**: 2026-12-25

**Status**: Draft

**Input**: Lead, 2026-12-25: "governance.r6_fixture_manifest, which compared the frozen 24 briefs and 24 songs with their hashes, isn't
registered any more, yet tests/fixtures/r6/README.md:9 says it fails on a change. Add one fast gate test that runs the existing
`fixture-manifest` check on the real files, with a plant that changes a copy. Look only at those fixture files; the closed folders
stay closed."

## Clarifications

### Session 2026-12-25

- Q: One row of the list names a file of the sealed set. Does the gate test open that file? → A: No. The row's own text counts in
  the hash over the list; the file is neither opened nor looked for, and the pass line says so. Lead default, reversible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A changed fixture file stops the gate (Priority: P1)

The experiments read 24 briefs, 24 lists of targets and 24 songs that were frozen on 2026-12-04. Their results only mean something
while those files stay as they were. Since 2026-12-15 nothing has compared them, so an accidental edit would reach the main
branch unseen. A person who changes, removes or adds such a file must see the gate fail, with the file named.

**Why this priority**: it is the whole feature.

**Independent Test**: run the check on the real files, then on copies with one planted change each.

**Acceptance Scenarios**:

1. **Given** the committed fixture files, **When** the gate runs, **Then** the check passes and says how many files it compared.
2. **Given** a copy in which one byte of a song is changed, **When** the check runs on it, **Then** it fails and names that song.
3. **Given** a copy in which a brief is missing, **When** the check runs on it, **Then** it fails and names that brief.
4. **Given** a copy with one more file among the songs, **When** the check runs on it, **Then** it fails and names that file.
5. **Given** a copy in which a song and its hash in the list were both changed, **When** the check runs on it, **Then** it fails,
   because the hash over the whole list no longer agrees.

---

### User Story 2 - The page beside the files tells the truth (Priority: P2)

The page beside the fixture files names a test that no longer runs. A reader must find the name of the test that does run, and what
it does not look at.

**Why this priority**: the check protects the files without it; the page only misleads.

**Independent Test**: the test named on the page is registered and runs in the gate.

**Acceptance Scenarios**:

1. **Given** the page, **When** a reader looks up the test it names, **Then** that test exists and runs in every gate.

### Edge Cases

- A checkout that turns line endings into Windows ones: the check names the files, as it does today.
- The list of hashes is missing or is not readable: the check fails and says so.
- A row in the list that belongs to the sealed set: it counts in the hash over the list, but the file it names is not opened.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One gate test MUST run the existing fixture check on the committed files: every listed file of the main set and the
  target schema has its recorded hash and size, no file of the main set is missing or unlisted, and the hash over the list agrees.
- **FR-002**: The same run MUST keep the existing rules on the main set: 24 of each kind, targets equal to their seeded draw, targets
  found in the brief's text, songs that match their brief, the seed list, no imitation request.
- **FR-003**: The run MUST NOT open, list or look for any path of the sealed set, and MUST NOT read the results folder. The pass
  line MUST say that these were not read.
- **FR-004**: The gate test MUST also show, on copies of the main set, that each of the four changes of User Story 1 (scenarios 2-5)
  is refused with the file or the list named. The committed files are never changed.
- **FR-005**: The existing check without the new choice, and its own planted cases, MUST behave as before.
- **FR-006**: The page beside the files MUST name the test that runs, and say that a run on the seal and on recorded results is not
  part of it.

### Key Entities

- **Main set**: 24 briefs, 24 target lists, 24 songs and one seed list.
- **List of hashes**: one row per file with path, hash and size, and one hash over all rows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 74 of 74 files (72 of the main set, the seed list and the target schema) are compared in every gate.
- **SC-002**: 4 of 4 planted changes are refused with the file or the list named; the untouched copy passes.
- **SC-003**: 0 paths of the sealed set and 0 result files are opened: the check gives the same pass on a copy that has neither.
- **SC-004**: The test takes at most 10 seconds on the gate machine.

## Assumptions

- The committed files are still those of 2026-12-04. If the first run shows a difference, the difference is reported and the files
  stay as they are.
- The rule that a recorded result names the current fixture hash stays outside the gate, because it reads the results folder.
- The earlier test name stays retired; the new test has a name of its own (decision of 2026-12-15 is not reversed).
- No product code changes; this is a development tool and a test.
