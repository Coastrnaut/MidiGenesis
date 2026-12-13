# Feature Specification: Find a genre profile by text and metre

**Feature Branch**: `feat/b1000-commands`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1442 AC-1: `midigenesis presets` accepts a search text matched case-insensitively against ids, names and composed forms ("Lo-Fi", "lofi" and
"lo fi" all find `lofi_hiphop`) and a metre filter (`--meter 3/4` lists only 3/4 profiles). Test `cli.presets.search_and_meter_filter`.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How does the musician give the text? → A: `--search TEXT`, as the command `strategies` does. A word without an option is still refused.
- Q: What are "composed forms"? → A: The same words written with a space, a hyphen, an underscore or joined. Letter case never counts.
- Q: Do the prompt words for a genre (the list that `aliases` prints) count too? → A: Yes. "Boom bap" finds what the prompt "boom bap" would choose.
- Q: What does a search without a result do? → A: It prints `0 presets` and ends with exit 0, as `strategies` does.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find a profile without knowing its id (Priority: P1)

A musician remembers "lo-fi" but not the id `lofi_hiphop`, or needs a genre in 3/4, and lists only what fits.

**Why this priority**: the list has more than 50 lines, and an id must be typed exactly.

**Independent Test**: run the command with the three spellings and with a metre, and read the ids.

**Acceptance Scenarios**:

1. **Given** the spellings "Lo-Fi", "lofi", "lo fi" and "LO_FI", **When** each is searched, **Then** all four lists are equal and hold `lofi_hiphop`.
2. **Given** `--meter 3/4`, **When** the profiles are listed, **Then** there is at least one, and every one is in 3/4.
3. **Given** a text and a metre, **When** both are given, **Then** only profiles that fit both are listed.
4. **Given** no option, **When** the command runs, **Then** its output is the same as before this feature.

### Edge Cases

- A text without any letter or digit, or an empty text, is refused (exit 2); it would match everything.
- The words of a profile are compared without the spaces between them, so a short text can also match across two words ("ph" finds `trip_hop`).
- A metre that is not written as N/D is refused (exit 2). 6/8 does not find 3/4: the metres are compared as written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `presets --search TEXT` MUST list every profile whose id, name or prompt word contains the text, whatever the letter case and whatever
  separates the words.
- **FR-002**: `presets --meter N/D` MUST list only profiles in exactly that metre.
- **FR-003**: With both options a profile MUST fit both.
- **FR-004**: The last line MUST give the number of profiles listed. Without options the output MUST stay as it was.
- **FR-005**: A text without letters or digits and a metre not written as N/D MUST be refused with exit 2 and a message that names the option.
- **FR-006**: The order of the list MUST stay the order of the full list.

## Success Criteria *(mandatory)*

- **SC-001**: Four spellings of one genre give the same list.
- **SC-002**: A metre filter lists no profile of another metre, and all profiles of the asked metre.

## Assumptions

- Profile names are written in plain English letters; accents are not matched.
