# Feature Specification: The studio starts with a profile of its own

**Feature Branch**: `feat/specs-done-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-5234; this spec was written afterwards

**Input**: MG-2212, AC-1: "The studio accepts --profile NAME at start, and all its settings for that run are read from and
written to that profile only, so two profiles never share settings." [fail: --profile is not accepted, or settings still go to
the one shared registry location.]

## Background

Nothing is built under this id. MG-5234 ("The studio can start with a profile of its own", passed) did the work and has a spec
of its own, `specs/5234-mg-5234-studio-profile-switch`, with the full list of what a profile holds. This spec states only what
MG-2212 asks and where the proof is.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: Is NAME a bare name? → A: No, it is a folder: `--profile <folder>`. MG-5234 decided that; two profiles are two folders.
- Q: Where are keys kept? → A: In memory only, for that run. The computer's key store is not asked.
- Q: Does a test start two own profiles side by side? → A: No. One profile is compared with the person's own places. That two folders share nothing follows from every place lying inside the profile's folder; a reader confirms it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Separate settings for one start (Priority: P1)

A musician, or someone who tries something out, starts the studio with a profile folder. Everything the studio keeps for that
run is in that folder, and the usual settings and keys stay as they are.

**Why this priority**: shared settings once put test songs into a person's recent songs and let a test read a stored key.

**Independent Test**: start with a profile and compare every place of a stand-in person before and after.

**Acceptance Scenarios**:

1. **Given** a person with settings, recent songs and a stored key, **When** the studio starts with a profile folder and
   closes, **Then** none of the person's files changed and their key store was not asked.
2. **Given** a start with a profile, **When** a part of the studio opens its settings without naming a file, **Then** it gets
   the profile's settings.
3. **Given** a second start with the same profile, **When** the window opens, **Then** the recent songs of the first are there.
4. **Given** `--profile` without a folder, misspelt or with a folder that can't be used, **When** the studio starts, **Then** it
   ends with exit code 2 and doesn't fall back to the person's settings.

### Edge Cases

- The profile folder would lie in one of the person's own places: refused.
- One thing is shared on purpose: the record that holds a Claude Code sign-in back, because a send that doesn't see it could
  cost money (MG-4858). It is not a setting and holds no key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST accept `--profile <folder>` at start and use that folder for the whole run.
- **FR-002**: With a profile, every setting MUST be read from and written to that folder only.
- **FR-003**: With a profile, the computer's key store MUST NOT be asked; keys stay in memory and end with the run.
- **FR-004**: A profile that can't be used MUST be refused with exit code 2, without falling back to the person's settings.
- **FR-005**: Two profiles in two folders MUST share no setting.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a start with a profile, 0 files of the person changed and their key store got 0 questions.
- **SC-002**: The same comparison reports changes for a start without the switch, so it can see them.
- **SC-003**: A build in which the settings stay at the shared place, or the computer's key store is used, makes a test fail.

## Assumptions

- Risk area: keys and consent (the consent record is one of the files in the profile), so planted faults count (decision 494).
- There is a red log from before the work: `MidiGenesis-tmp/slot4-next/5234-red.log` (sha256 90e7a40b53), at 25dc32f67e.
  `leavesThePersonAlone` failed there for all 7 kinds of start. That isn't a planted fault in the finished code.
- No log of a planted-fault run exists. The patches are written in `MidiGenesis-tmp/slot4-next/faults-5234/` and were never
  run. SC-003 is therefore open, with a task of its own.
