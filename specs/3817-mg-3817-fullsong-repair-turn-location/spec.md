# Feature Specification: Full-song repair turn names the failing place

**Feature Branch**: `feat/g-fullsong-repair`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3817 (split from MG-1144 criterion 2; research ruling 2026-12-21: a setting that is off by default, the same for every arm of a run)

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Is the 20-line cut of the shared issue text kept in the repair turn? → A: No. The acceptance says every issue; each issue the
  check keeps gets a line. The check itself keeps a bounded number and says so when there were more.
- Q: Which place does an issue get that has no entry, or whose entry has no valid start? → A: The window's place, in words that say
  it is the window's: section, track, first bar with beat 1, last bar.
- Q: Does the text get its own hash? → A: Yes, recorded beside the two existing ones, which do not change.
- Q: Which draft do the lines describe when an attempt had several? → A: The attempt's last draft, the same one the codes come from.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next attempt is told where the wrong notes are (Priority: P1)

A researcher runs the full-song study with the new setting on. When every draft of an attempt was rejected and the window
gets another attempt, the request of that attempt names the place of every issue: section, track alias, bar and beat.

**Why this priority**: today that request carries issue codes only, so the model learns what was wrong but not where.

**Independent Test**: run one window with a scripted wrong answer in each arm and read the request that was sent.

**Acceptance Scenarios**:

1. **Given** the setting is on and a scripted answer has a note with a wrong pitch and a note on an unknown track, **When** the
   next attempt starts, **Then** its request has one line per issue and each line names a section, a bar and a beat, and the
   track by the alias the model knows it by.
2. **Given** the same window and the same wrong answer in the plan, plan-with-feedback and tool arms, **When** the next attempt
   starts, **Then** the request text is the same bytes in all three.
3. **Given** a scripted answer that is not JSON, **When** the next attempt starts, **Then** its one issue names the window's own
   place, because the answer has no place of its own.

---

### User Story 2 - Runs without the setting stay as they were (Priority: P1)

Finished and frozen experiments must not change. A run that does not give the setting, or gives it as off, sends the same
repair text as before.

**Why this priority**: a changed request makes runs before and after impossible to compare.

**Independent Test**: run the same window without the setting and compare the request with the codes-only text.

**Acceptance Scenarios**:

1. **Given** the setting is not given, **When** a window gets another attempt, **Then** the request is byte-equal to the
   codes-only text, and neither the result nor the resume settings name the new setting.
2. **Given** the setting is given, **When** the run ends, **Then** the result states whether it was on and the hash of the text.
3. **Given** a resumable run was started with the setting on, **When** it is resumed with it off, **Then** the resume is refused
   before anything is sent.

### Edge Cases

- More than 20 issues: every issue still has its line; the 20-line cut of the feedback and check-tool text does not apply here.
- An issue about an entry without a valid start, about a removed note (only its id is known) or about the whole answer: its line
  names the place of the window. No bar is invented for the entry.
- An attempt that ended because the provider failed: there is no further attempt, as today.
- The value of the setting is neither yes nor no: refused before anything is written or sent.
- The offline run has no attempts: the setting is recorded and has no effect.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The full-song run MUST accept the option `--repair-turn-location yes|no`. Not given means no. Another value MUST be
  refused with exit code 2 before anything is written or sent.
- **FR-002**: With the setting on, the repair turn MUST keep its codes and add one line for every issue of the attempt's last
  draft: code, path, message and place, without a cut.
- **FR-003**: Every line MUST name a section, a track, a bar and a beat: those of the wrong entry where its start is known, else
  those of the window, said to be the window's.
- **FR-004**: The repair turn MUST be made in one place for all arms, so that the same draft gives the same bytes in every arm.
- **FR-005**: The text MUST pass through the unchanged privacy layer: a private track name is replaced by its alias and a path is
  withheld, as in every other turn. The text MUST NOT contain advice or the content of the wrong notes.
- **FR-006**: Without the setting, or with no, the repair turn MUST be byte-equal to the codes-only turn, and the two existing
  issue texts and their hashes MUST NOT change.
- **FR-007**: When the option is given, the result MUST record its value, and with yes the hash of the repair text; the resume
  settings MUST hold the same facts, so that a resume with another value or another text is refused. When it is not given, no
  new field appears in either.
- **FR-008**: With the setting on, the dry run's worst-case price MUST be based on a repair turn with the largest number of issue
  lines when that is longer than the first request.
- **FR-009**: Tests MUST use scripted answers only; no provider is contacted.

### Key Entities

- **Repair turn**: the request that opens the second or a later attempt of a window.
- **Place**: section (counted from 0), track name as the model knows it, bar and beat (counted from 1).
- **Repair text hash**: SHA-256 of the lines of a fixed set of issues; it changes when the wording changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the setting on, 100% of the issues of a rejected answer have a line with section, track, bar and beat, also
  with 25 issues.
- **SC-002**: The repair turns of the three arms for the same wrong answer differ in 0 bytes.
- **SC-003**: Without the setting, the repair turn differs from the previous version in 0 bytes.
- **SC-004**: Putting the codes-only turn back while the setting is on makes `fullsong.repair_turn_location` fail.

## Assumptions

- "Every issue" is read literally, so the 20-line cut of the shared text does not apply to the repair turn. The number of lines is
  bounded by the number of issues the check keeps.
- The previous answer is not repeated in the repair turn. The acceptance asks for the place only; adding the answer would be a
  second change to the arms and needs its own ruling.
- One run has one arm; "the same for every arm of a run" means that the same option value gives the same text whatever arm it is
  used with. The study protocol sets one value for all arms and the result shows it.
- Depends on MG-1144 (one check per draft) and MG-3820 (position of an entry). Out of scope: MG-3818, MG-3819.
