# Feature Specification: Originality screen in the studio (MG-3808)

**Feature Branch**: `feat/g-originality-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3808, the rest of MG-2633 (AC-10, AC-11 and AC-12 there), on top of MG-669.

## Clarifications

### Session 2026-12-21

Autonomous run: each question was answered with the recommended default, recorded as a reversible agent decision.

- Q: Where in the studio does the screen live? → A: On a page "Originality" of the Evaluation panel. It needs no new menu
  entry and no new window.
- Q: Which mode does the exported file use? → A: The mode `top`, as the bundle writer does everywhere. The page starts
  with this mode and says that the exported file always uses it.
- Q: Are chosen references kept with the song? → A: No, only until the program closes. A stored list with paths would
  put private file names into the project.
- Q: What does the page do while a screen runs? → A: The buttons are off and the page says that it is running; the
  window keeps painting.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose references and run the screen in the studio (Priority: P1)

A person has a song open. In the Evaluation panel they open the page "Originality", add one or more reference files, say
for each whether it is their own work or who approved it, and run the screen. The page shows every reference with its
version and approver, the outcome, and for each hit where it is in the song and in the reference.

**Why this priority**: today the studio can write the screen's file only without references, which screens nothing.

**Independent Test**: in the real window a synthetic reference is added with an approver, the screen runs and finds the
planted copy, and the record shows who approved the reference.

**Acceptance Scenarios**:

1. **Given** an open song that quotes a synthetic reference, **When** the person adds that reference with the name of the
   approver and runs the screen, **Then** the page says "hit" and shows the reference, its version, who approved it and
   both places.
2. **Given** a reference marked as approved without the name of an approver, **When** the person adds it, **Then** it is
   refused with a sentence that asks for the name.
3. **Given** no references, **When** the person looks at the page, **Then** the run button is off and the page says that
   a reference is needed.

### User Story 2 - The export has the same screen (Priority: P1)

A person exports the bundle of the song. The file with the screen report holds the references chosen in the studio and is
the same, byte for byte, as the file that the bundle writer makes for the same song and references.

**Why this priority**: an export that says "not screened" after a screen, or something else than the page, misleads.

**Independent Test**: the file from the window's export and the file from the bundle writer are compared byte for byte,
with and without references.

**Acceptance Scenarios**:

1. **Given** chosen references, **When** the bundle is exported from the window, **Then** its screen file equals the one
   of the bundle writer and names the references.
2. **Given** no references, **When** the bundle is exported, **Then** the file says "not screened", as before.

### Edge Cases

- A file that cannot be read, or of an unknown kind: refused with a sentence; the list is unchanged.
- Two references with one name: refused with a sentence.
- The song changes after a run: the page says that the result is of an earlier state of the song.
- The page opens another song: the references stay chosen until removed; the result is marked as old.
- Closing the program: the references are not kept; the page says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST let a person add reference files, name them, state their approval, the approver and an
  optional version, and remove them again.
- **FR-002**: A reference that is not the person's own work MUST have the name of who approved it.
- **FR-003**: The studio MUST run the screen of the open song against the chosen references in each of the three modes,
  and show the outcome, the hits and, where the report has them, the bars in both songs.
- **FR-004**: The page MUST show for every reference its name, version, approval and approver as they are in the report.
- **FR-005**: The page MUST show the error rates of the mode with the statement that they come from planted synthetic
  pairs, and MUST say that the screen is no judgement of rights or merit.
- **FR-006**: The bundle export of the studio MUST write the screen file with the chosen references, equal byte for byte
  to the file of the bundle writer. The page MUST say that this file always uses the mode `top`.
- **FR-007**: The page MUST say when its result belongs to an earlier state of the song.
- **FR-008**: While a screen runs, the page MUST say so and a second run MUST NOT start. Every control MUST have a name for a screen reader and MUST be reachable by keyboard.
- **FR-009**: The screen MUST change nothing in the song, open no connection and keep no reference after the program ends.
- **FR-010**: Reading a reference file MUST follow the same rules as the command (`studio screen`).

### Key Entities

- **Chosen reference**: file, name, approval, approver, version.
- **Result**: the report of the last run and the state of the song it belongs to.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A person can add a reference and run the screen on one page, without another program.
- **SC-002**: 100% of the references in a result show an approver or "own work".
- **SC-003**: The exported file and the file of the bundle writer differ in 0 bytes.
- **SC-004**: 0 notes of the song change.

## Assumptions

- The page is a tab of the Evaluation panel, so that no new menu entry is needed.
- The report, the versions and the rates are those of MG-3806 and MG-3807.
- The product records what the person states about an approval; it cannot check it.
