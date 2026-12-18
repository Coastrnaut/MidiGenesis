# Feature Specification: Product limits are stated, and deleted transcripts are gone (MG-3533)

**Feature Branch**: `feat/mg-3529-3533-docs`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3533 (source RP-774). Scope: rows E2 to E5 and E7 of research's
`docs/lab/research-review-audit/engineering-wording.tsv` (branch research/paper). AC-1: "The five rows are applied, or
each has a reason why not." AC-2: "After a transcript is deleted its text is in no file of a test workspace (database,
log and temporary files searched for a planted phrase); the song is unchanged." MG-2537 (the warning before a delete)
is separate.

## Background

Research found limitations that were stated only in reference pages that have since been removed. The rows:

- **E2** (privacy and security guide): the pre-acceptance network probe samples every 5 ms, so it could miss a very short
  connection made outside the proxy path.
- **E3** (privacy and security guide): redaction works by patterns and can miss unusual formats, so read the payload
  preview before sending.
- **E4** (professional guide): the workflows have automated tests only; no person has been observed using them, and
  screen-reader and usability checks by a person are still open (MG-540).
- **E5** (professional guide): recovery is tested with stopped processes, not with a real power cut.
- **E7** (reference pages): if those pages are removed, move their limitation sentences to the README or the maintained
  guides first.

Encrypted transcripts can be deleted one by one, by expiry or all at once. The guides say deletion keeps the music; no
test shows that the deleted text is gone from every file of the workspace.

## Clarifications

### Session 2026-12-18

Autonomous run (lead-agent defaults, reversible):

- Q: Should E5 keep research's words "a simulated abrupt stop"? → A: No. The recovery tests kill the process (the
  crash test says so and claims no power cut), so the guide says "by stopping the process abruptly (killing it), not
  with a real power cut".
- Q: Is E4's "still open (MG-540)" true while MG-540 is recorded pass? → A: Yes. MG-540's real validation (the owner's
  screen-reader walkthrough) is still pending in the ledger; the guide says the checks by a person are still open.
- Q: How does the test delete transcripts? → A: Through the transcript controls dialog's "delete all", as a person does,
  with the confirmation accepted; it runs on every platform because the test cipher needs no Windows protection.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader learns the product's limits (Priority: P1)

A person reading the privacy and security guide or the professional guide finds the limits of the network probe,
redaction, the testing of the workflows and of recovery, stated next to the claims they qualify.

**Why this priority**: AC-1; claims without their limits overstate what was shown.

**Independent Test**: read the four places; each limit sentence is present and matches the code or the recorded
evidence.

**Acceptance Scenarios**:

1. **Given** the privacy guide's "Nothing before you accept" item, **When** read, **Then** it states the 5 ms sampling
   and that a very short connection outside the proxy path could be missed.
2. **Given** the privacy guide's list of what MidiGenesis cannot see, **When** read, **Then** it states that redaction
   works by patterns and can miss unusual formats, and advises reading the payload preview.
3. **Given** the professional guide's introduction, **When** read, **Then** it states that its workflows have automated
   tests only and that checks by a person (screen reader, usability) are still open, naming MG-540.
4. **Given** the professional guide's recovery choices, **When** read, **Then** it states that recovery is tested by
   stopping the process abruptly, not with a real power cut.
5. **Given** row E7, **When** the feature's record is read, **Then** it gives the reason no further move is needed (the
   reference pages were already removed; their limitations are in the maintained guides).

### User Story 2 - A deleted transcript leaves no copy (Priority: P1)

A person deletes encrypted transcripts. Afterwards no file of the workspace (database, its journal or write-ahead log,
temporary files) holds the stored text, and the song, its history and its candidate are unchanged.

**Why this priority**: AC-2; deletion must mean the text is gone.

**Independent Test**: an automated case plants a phrase in a transcript of a real workspace on disk, shows the stored
form is found in the workspace files before deletion, deletes all transcripts, closes the workspace and searches every
file in its folder.

**Acceptance Scenarios**:

1. **Given** a workspace on disk with a saved transcript holding a planted phrase, **When** its files are searched
   before deletion, **Then** the stored form of the phrase is found (the search works).
2. **Given** the same workspace, **When** every transcript is deleted and the workspace is closed, **Then** neither the
   stored form nor the plain phrase is found in any file of the workspace folder.
3. **Given** the same workspace, **When** it is reopened after deletion, **Then** the song's current version, its
   history and its stored music are unchanged.

### Edge Cases

- The workspace keeps a write-ahead log beside the database; it is searched too, and whatever temporary files exist in
  the folder at the time of the search.
- If the phrase is found after deletion, that is a product defect: it is reported to the lead with the file it was found
  in and is not fixed under this feature.
- Copies in earlier backups or exports are outside the workspace folder; the guides already say they can remain.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Row E2 MUST be applied to `docs/guides/privacy-security.md`, with the sampling period equal to the probe's
  code.
- **FR-002**: Row E3 MUST be applied to `docs/guides/privacy-security.md`.
- **FR-003**: Row E4 MUST be applied to `docs/guides/professional.md`.
- **FR-004**: Row E5 MUST be applied to `docs/guides/professional.md`, worded to match the recovery tests (a killed
  process, not a power cut).
- **FR-005**: Row E7 MUST be answered with a recorded reason in this feature's folder.
- **FR-006**: An automated test MUST show, on a workspace on disk, that the stored text of deleted transcripts is in no
  file of the workspace folder after deletion, that the search finds it before deletion, and that the song is unchanged.
- **FR-007**: No product code changes; a found copy is reported, not fixed.

### Key Entities

- **Planted phrase**: a unique text saved in a transcript only to be searched for.
- **Workspace folder**: the folder holding the workspace database and every file the store creates beside it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 rows E2-E5 applied; E7 has 1 recorded reason.
- **SC-002**: After deletion, 0 files of the workspace folder hold the planted phrase in stored or plain form; before
  deletion at least 1 does.
- **SC-003**: The song's version, history length and stored music are identical before and after deletion.
- **SC-004**: The jargon check and the guide fact checks pass with 0 findings; the documentation count is unchanged.

## Assumptions

- The test uses a test-only cipher whose stored form is known, so the search can look for the exact stored bytes; the
  real cipher's output differs per call and cannot be planted.
- "Log" in AC-2 is read as the database's journal and write-ahead log; the workspace writes no other log file into its
  folder.
- The lead approved a test-only change in the existing transcript controls test (2026-12-18).
