# Feature Specification: Full-song validation feedback names the musical position of each issue

**Feature Branch**: `feat/g-unblock-2` (spec folder `specs/3820-mg-3820-fullsong-issue-text-positions`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3820, moved out of MG-1144 criterion 2 by the lead on 2026-12-21 after research's ruling: a change to the issue
text is a new id, never an edit. While a full song is composed, the program checks each draft of a window and tells the
model what is wrong. The privacy layer replaces the technical path in each issue line with `[path]`, so the model is told
that "pitch must be 0..127" but not for which note.

## Clarifications

### Session 2026-12-21

Autonomous run: research's ruling is applied as given; the other answers are reversible defaults.

- Q: What may the added text say? → A: The position only: entry number, section, track alias, bar, beat. No advice and no
  hint at the right note (ruling).
- Q: Counted from what? → A: Exactly as the draft and the window request count. Entry numbers count from 0, like the position
  in the draft's own list. Sections count from 0, like `section` in the window request. Bars count from 1, like `from_bar` in
  the request and `bar` in a finding. The draft has no beats, only ticks; the beat is counted from 1 within its bar, as bars
  are. The line itself states each base, because the bases differ.
- Q: Where does the position come from? → A: From the entry of the draft just checked. A removed note, or a changed note
  without a new start, gives only an id in the draft, so only its entry number is told. The place it has in the song is not
  looked up.
- Q: What if a part is not known? → A: That part is left out. Nothing is guessed. A finding has a bar but no beat, so no beat
  is told. A track name the song does not have is not repeated.
- Q: Which hash does a pinned run compare with? → A: The hash of the text in use. A run pinned to the text without positions
  is refused before anything is sent, so the two texts cannot be mixed by mistake.
- Q: What of runs that offer the check tool without a study option? → A: They send issue text too, so their record holds the
  two hashes as well (FR-008).

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who compares study arms that must see the same text, and the person whose song is being
composed, who pays for every repair that misses.

### User Story 1 - The model is told which note is wrong (Priority: P1)

When a draft is refused, each issue line sent to the model ends with the position of the wrong note in that draft.

**Why this priority**: it is the reason for the feature; without it a repair has to guess.

**Independent Test**: `fullsong.issue_text_positions` on the scripted mock provider: a late window gets a draft with one note
on an unknown track and one with pitch 200; the text really sent names both notes.

**Acceptance Scenarios**:

1. **Given** arm P+ and a refused draft, **When** the next request is sent, **Then** its line for the wrong pitch ends with the
   entry number, section, track alias, bar and beat of that note.
2. **Given** arm T and the same draft passed to `window_check_draft`, **When** the tool's result is sent, **Then** its issue
   lines are byte-equal to those of scenario 1, both read after the privacy layer.
3. **Given** a planted build without the position, or with one count off by one, **When** the test runs, **Then** it fails.

---

### User Story 2 - Nothing is guessed (Priority: P1)

An issue that has no position in the draft keeps the line it had.

**Why this priority**: a wrong position is worse than none.

**Independent Test**: `fullsong.issue_text_positions_limits`.

**Acceptance Scenarios**:

1. **Given** an issue about the whole draft, a lock or an entry the draft does not have, **When** its line is written, **Then** the
   line has no position.
2. **Given** a draft that is not JSON, **Then** the line is unchanged: `ingest.json: the draft is not valid JSON`.
3. **Given** 25 issues, **Then** they are sorted and cut to 20 first, and each of the 20 lines is the line without a position
   plus its own position.
4. **Given** a planted build that guesses a position for an issue without one, **When** the test runs, **Then** it fails.

---

### User Story 3 - Runs with different text are never pooled (Priority: P1)

The record of a run says which issue text the model was sent.

**Why this priority**: pooling runs with different text would bias the study.

**Independent Test**: `fullsong.issue_text_hash`.

**Acceptance Scenarios**:

1. **Given** a study run or a run that offers the check tool, **When** its record is written, **Then** it holds the hash of the
   text in use and, beside it, the hash of the text without positions, and the two differ.
2. **Given** a run pinned to the hash of the text without positions, **When** it starts, **Then** it is refused (exit 7) before
   anything is written or sent.
3. **Given** a planted build that writes the old hash for the new text, **When** the test runs, **Then** it fails.

### Edge Cases

- The start of a note is negative or beyond the allowed range: entry number and track only.
- The bar lies in no section of the song: the section is left out.
- The track is missing, not text, unknown or ambiguous: the track is left out.
- The song's track names are private: the privacy layer replaces the name by its alias, as in every other text.
- A note does not start on a beat: the beat it starts in is told, without the remainder.
- The repair turn between two attempts: unchanged, codes only (MG-3817 owns it).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each issue line sent to the model in arm P+, and each issue line of the `window_check_draft` tool, MUST end with
  the position of its entry in the draft just checked, when it has one.
- **FR-002**: The position MUST be ` (counted from 0: <entry> <i>[, section <s>][; track <name>][; counted from 1: bar <b>[, beat
  <n>]])`, where `<entry>` is `added note`, `removed note`, `changed note` or `finding`.
- **FR-003**: The entry number and the section MUST count from 0, the bar and the beat from 1, and the line MUST say so.
- **FR-004**: The position MUST be read from the draft just checked. The song supplies only its bars, sections and own track
  names. A part that is not known MUST be left out, and an issue without an entry MUST get no position.
- **FR-005**: The position MUST hold no advice and no hint at the right note, and no text of the draft.
- **FR-006**: One shared formatter MUST write the lines for every arm and the tool. The text as sent, after the unchanged
  privacy layer, MUST be byte-equal in both arms for the same draft.
- **FR-007**: The sort and the cut to 20 lines (MG-1144 FR-005) MUST happen before the position is added. The line for a draft
  that is not JSON MUST stay as it is.
- **FR-008**: The record MUST hold `issue_text_sha256`, the hash of the text in use, and beside it
  `issue_text_without_positions_sha256`, the hash MG-1144 froze. A study run holds them in its `fsd` block, another run that
  offers the check tool in an `issue_text` block. The settings a resumed run must match MUST hold the hash of the text in use.
- **FR-009**: A run pinned with `--issue-text-sha256` MUST be compared with the hash of the text in use; another value is refused
  as in MG-1144 FR-004.
- **FR-010**: Exception to MG-1144 FR-011: `window_check_draft` (offered only with `--rich-tools yes`) returns lines with
  positions, and the record of such a run gains the `issue_text` block and its resume setting. Every other default run MUST
  stay byte-identical.
- **FR-011**: Extension of MG-1144 FR-013: an issue line and the recorded lines may also hold numbers and the song's own track
  name. Model text stays excluded, and the privacy rule MUST NOT change.
- **FR-012**: The repair turn between two attempts MUST stay codes-only.
- **FR-013**: All tests MUST use the scripted mock provider with no transport; no test reads a key file.

### Key Entities

- **Position**: entry kind and number, section, track, bar and beat of one entry of a draft.
- **Issue text**: the lines of one check, in one of two forms: without positions (MG-1144) and with positions (in use).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 planted wrong notes are named exactly in the text as sent, in 2 of 2 arms, with byte-equal lines.
- **SC-002**: Every issue without a position (9 of 9 cases) keeps its line, and 20 of 20 lines of a 25-issue draft keep their
  order.
- **SC-003**: 2 of 2 record forms hold both hashes, and a run pinned to the old text is refused with nothing written.
- **SC-004**: 4 of 4 planted faults fail the test the ledger names for them: position missing, one count off by one, position
  guessed, old hash written for the new text.

## Assumptions

- MG-1144 supplies the shared check, the sort, the cut, the line format without positions and its frozen hash
  f3e8ba12483a6b170b75f6e3168dacf2eac455d62be4ab7e68e24bb287aee37b. Both ids reach main together, so no released build sends the
  text without positions.
- The hash of the new text is taken from the output of the built program, then frozen in the tests. A later change is a new id.
- Out of scope: the repair turn between attempts (MG-3817), changes to correct notes (MG-3818), generator or tool origin in the
  record (MG-3819).
