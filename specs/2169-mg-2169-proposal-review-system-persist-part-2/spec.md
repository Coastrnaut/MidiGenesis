# Feature Specification: Accept a proposal made on an older version, when asked

**Feature Branch**: `feat/b1000-studio-edit-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2169 (ledger AC-2): "A stale proposal disjoint from the newer edits is merged three-way only when the user asks;
the result is re-checked against locks and validators as a new revision, and overlaps are refused (stale refusal stays the
default). The completion rate leaves the product AC and becomes a research experiment on the X4b arm with its falsification
rule."

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How does the person ask? → A: With --merge-stale in the accept call. The default stays the stale refusal.
- Q: May --base be any text when the option is given? → A: No. It must be an earlier version of the main song, so a wrong version is still caught.
- Q: Is the existing accept of an older proposal against the newest version changed? → A: No. The person named the newest version as reviewed; that path is tested and stays.
- Q: What counts as an overlap besides the same note? → A: What MG-1238 already compares: chords, key, meter and tempo, sections and the proposal's own tracks, in its bars.
- Q: Can the person accept a clash anyway? → A: Not with this option. They can review the newest version and accept against it, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accept an older proposal without reading the song again first (Priority: P1)

A person reviewed a proposal, then changed another place of the song. `studio proposals accept` refuses the proposal,
because the song moved on. The person now repeats the command with `--merge-stale` and gets both: their edit and the proposal.

**Why this priority**: without it the person has to look up the newest version by hand, and nothing then tells them that the
proposal was written for other chords.

**Independent Test**: stage a proposal, edit another place, accept without and with the option.

**Acceptance Scenarios**:

1. **Given** a proposal and a newer edit elsewhere, **When** the person accepts with the version they reviewed and without the
   option, **Then** it is refused as stale, as today, and the song is unchanged.
2. **Given** the same, **When** the person accepts with the option, **Then** exactly one version is added after the newest
   one. It holds the proposal's change and the newer edit, and the proposal is marked accepted.
3. **Given** the same, **When** the person tries it with `--dry-run`, **Then** the report shows what would be taken and
   nothing is stored.

### User Story 2 - Overlaps stay refused (Priority: P1)

**Why this priority**: merging over newer work would lose it without a word.

**Independent Test**: repeat with newer edits that overlap and check the refusal.

**Acceptance Scenarios**:

1. **Given** the newer edit changed the same note, **When** the person accepts with the option, **Then** it is refused with
   the existing conflict refusal.
2. **Given** the newer edit changed the chords, key, meter, tempo, sections or the proposal's own tracks in the bars of the
   proposal, **When** the person accepts with the option, **Then** it is refused and the message names what changed and the
   bars.
3. **Given** the newer edit locked what the proposal changes, **When** the person accepts with the option, **Then** it is
   refused and the lock is named.
4. **Given** the merged song would have a clash between parts that neither the current song nor the proposal had, **When** the
   person accepts with the option, **Then** it is refused and the message names the clash.
5. **Given** any of these refusals, **Then** the song is unchanged and the proposal stays open.

### Edge Cases

- The version given with `--base` is not a version of the main song (never was, or lies more than 1000 versions back): refused
  as stale, with the option too.
- The song changes again between the check and the commit: refused as stale.
- The proposal is already decided: refused as today.
- The proposal changes more than notes (chords, tempo, sections, track settings): the whole song counts as its range, and
  every track as read.
- The proposal adds a track and the newer edit added a track of the same role: refused.
- The option is given although nothing changed since the proposal was made: accepted as without it.
- `--base` names the newest version and the option is not given: an older proposal is accepted through the existing merge, as
  today, because the person reviewed the newest version.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Without the option the command MUST behave exactly as before, including the stale refusal.
- **FR-002**: `--merge-stale` MUST allow a `--base` that is an earlier version of the main song. It MUST be given in the call
  itself; no setting may turn it on.
- **FR-003**: With the option and a song that changed since the proposal was made, the command MUST refuse when, in the bars of
  the proposal, the chords, key, meter, tempo, sections or notes of the proposal's own tracks changed, or when the song has
  gained a track of the same role as a track the proposal adds.
- **FR-004**: With the option it MUST refuse when the merged song has a clash between parts that neither the current song nor
  the proposal on its own version had.
- **FR-005**: The merge MUST be the existing three-way merge of the proposal's version, the proposal and the newest version,
  and the result MUST be stored through the existing accept path as one new version, with its lock, validity and version
  checks.
- **FR-006**: Every refusal MUST leave the song and the proposal's state unchanged and end with exit code 7. Outside a dry run
  the refusal MUST be recorded with its code like the stale and locked refusals.
- **FR-007**: A message to the person MUST name tracks by their name and places by bar number.
- **FR-008**: The answer MUST say whether the older-version check ran (`passed`) or was not needed, but only when the option was
  given. The history text of the new version MUST say that the proposal was merged onto a newer version.

### Key Entities

- **Older proposal**: an open proposal whose starting version is no longer the newest one.
- **Older-version check**: compares the proposal's version with the newest one in the bars of the proposal.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After an accepted merge both changes are in the song: 0 notes of the newer edit lost, 0 notes of the proposal lost,
  exactly 1 version added.
- **SC-002**: In each planted overlap of User Story 2: 0 versions added and the proposal still open.
- **SC-003**: Existing calls give the same answers as before.

## Assumptions

- The option belongs to the command line, where proposals are accepted against a named version. The studio windows keep their
  own way: the Develop idea window prepares a part again (MG-1633), and the candidate window merges and compares.
- The completion rate is not a product requirement; research owns that experiment.
- A role's read set is not stored with a proposal, so notes of other tracks count as read only when the proposal changes more
  than notes. Otherwise the clash check covers them.
