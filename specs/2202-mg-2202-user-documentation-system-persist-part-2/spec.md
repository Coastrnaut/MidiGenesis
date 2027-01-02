# Feature Specification: A patch that fails leaves the song unchanged

**Feature Branch**: `feat/specs-done-b-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-155, MG-159 and MG-144; this spec was written afterwards

**Input**: MG-2202, AC-3: "When any directive of a patch fails, including the last one, the composition is left
byte-identical, and the threat model lists the tests that show it" [fail: a failure in the last or a middle directive
leaves the earlier directives applied].

## Background

Nothing is built under this id. The work has specs of its own: patches written in a plan under MG-155
(`specs/155-mg-155-exact-note-directives`), patches made of operations under MG-159 (`specs/159-mg-159-mgl-patches`) and the
threat register under MG-144 (`specs/144-mg-144-security-threat-model`). The ledger name ("user documentation, system:
persist") names the wrong subject; the scope line of the row says "MGL patch apply", and this spec follows that.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: Which patches are meant? → A: Both kinds: the PATCH statements of an MGL plan, and the list of operations that an editor or an AI proposes against a stated revision of the song.
- Q: What does "byte-identical" compare? → A: The whole song in its written form, before and after the refused patch; for the operations, the plan and the revision as well.
- Q: Which list of tests counts? → A: The threat register entry on hostile MGL input (T20), and the page generated from it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused patch does no harm (Priority: P1)

A person or an AI sends a patch of several steps. One step can't be done. The patch is refused, the failing step is named
and the song is exactly as it was.

**Why this priority**: a half-applied patch is a song that nobody wrote, and the person wouldn't see it.

**Independent Test**: put a bad step at each place of a good patch and compare the song before and after.

**Acceptance Scenarios**:

1. **Given** three good operations, **When** a bad one is put first, in the middle or last, **Then** each time the patch is
   refused, the bad operation is named by its place, and song, plan and revision are unchanged.
2. **Given** two PATCH statements of which the second touches a locked section, **When** they are applied, **Then** the patch
   is refused and the change of the first statement isn't in the song.
3. **Given** the threat register, **When** a person reads the entry on hostile MGL input, **Then** it lists the tests that
   show this.

### Edge Cases

- A patch made for an older revision of the song: refused, nothing changes.
- Random patches of one to four directives: each refused one leaves the song unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: If any step of a patch fails, at any place including the last, the song MUST stay byte-identical.
- **FR-002**: The refusal MUST name the step that failed.
- **FR-003**: The threat register and its generated page MUST list the tests that show FR-001.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With one bad operation at each of the four possible places of a patch of four, 0 of 4 patches change the song.
- **SC-002**: Of 1,000 random patches, more than 50 are refused and none of those changes the song.
- **SC-003**: Every test that the register names for this exists.

## Assumptions

- For PATCH statements, a failure in the last of two statements is checked by a fixed case; other places are reached by the
  random patches, not one by one. For operations every place is checked.
- No fault is planted. AC-3 doesn't ask for a planted one; a half-applied patch would show as a difference in the checks of
  SC-001 and SC-002.
- Undo of a patch that was applied is a matter of MG-159, not of this id.
