# Feature Specification: A time stop keeps the finished work and lists the rest

**Feature Branch**: `feat/g007-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1631 (ledger AC-2): "When a time limit stops generation, the last completed section is kept and the
remaining work is listed apart from the limit message." Test `backlog.cap_0228.ac02_time_stop_keeps_last_section`.
Fail: the partial section is lost, or the remaining work is mixed into the error.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which exit code does the compose command end with after a time stop? → A: 9, "budget" in the shared exit-code
  table (a time limit is part of the run's budget); the draft is still written and named in the output.
- Q: From when is the time limit counted? → A: From the start of the compose, plan stage included.
- Q: Is the time stop checked inside a part that is being written? → A: No; a part that started finishes (its provider
  call may still be refused by the existing shared budget), the check is made before each part starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A time limit ends the compose without losing work (Priority: P1)

A musician composes a whole song in their song workspace with a time limit ("at most 10 minutes"). The song is written
part by part, section by section, in a fixed order of stages. When the limit is reached the compose stops before the next
part. Every part already written stays on the draft the compose produced, and the musician sees which sections are
complete, which is the last complete one, and, as a separate list, what was not written yet.

**Why this priority**: a long compose that runs out of time today either loses the stop reason or mixes the unfinished
work into an error, so the person cannot tell what they have.

**Independent Test**: compose a song with a time limit that runs out during the last stage; check the draft holds every
part written before the stop, the complete sections are reported, and the remaining parts are listed separately from the
limit message.

**Acceptance Scenarios**:

1. **Given** a compose with a time limit that runs out during the last stage, **When** the compose stops, **Then** the
   draft holds every part written before the stop, the report names the complete sections and the last complete one, and
   the remaining parts (section, part, bars, stage) are listed in their own list, not inside the limit message.
2. **Given** the same, **When** the person looks at main, **Then** main is unchanged.
3. **Given** a time limit that runs out before any section is complete, **When** the compose stops, **Then** the parts
   written so far stay on the draft, the report says no section is complete, and every unwritten part is listed.
4. **Given** a compose with no time limit, or one that is never reached, **When** it finishes, **Then** the report has no
   time stop and the result is the same as today, byte for byte.

---

### User Story 2 - The same from the command line (Priority: P2)

The musician runs the compose command with a time limit in seconds. It shows the time stop: the limit message on one
line and the remaining parts listed after it.

**Why this priority**: the command line is where a person starts a whole-song compose with options.

**Independent Test**: run the command with the smallest limit, read its text and its JSON answer.

**Acceptance Scenarios**:

1. **Given** the compose command with a time limit, **When** the limit stops it, **Then** the text output has a line
   with the limit message, then a list of remaining parts, and the JSON answer carries the time stop record with
   separate fields for message, complete sections and remaining parts; the exit code is 9 (budget).
2. **Given** a time limit that is not a whole number of seconds from 1 to 604,800, **When** the command runs, **Then**
   it is refused as a usage error and nothing is written.

### Edge Cases

- The limit runs out while a part is being written: that part finishes; the stop happens before the next part starts.
- The limit runs out during the review stage's place in the order: the review stage does not run after a time stop, and
  the report says it was skipped because of the time stop.
- A part that failed or conflicted for another reason before the stop is not "remaining work"; it keeps its own outcome.
- The provider variants already refuse a provider call after the time is up; those refused parts are listed as
  remaining work too.
- The song has one section: complete sections are either none or that one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A time limit, counted from the start of the compose, MUST stop the whole-song compose before the next part starts, for every variant (offline and
  the provider variants).
- **FR-002**: Every part written before the stop MUST stay on the compose's draft branch; nothing written is undone.
- **FR-003**: The result MUST carry a time stop record with: the limit message (the limit and that it was reached), the
  complete sections (every part of the section written), the last complete section (or none), and the remaining parts,
  each with section, part (track), bars and stage.
- **FR-004**: The remaining parts MUST be a list of their own; the limit message MUST NOT contain them.
- **FR-005**: After a time stop the review stage MUST NOT run; the result says it was skipped because of the time stop.
- **FR-006**: Main MUST NOT change; the compose still only writes draft branches.
- **FR-007**: Without a time stop the result and every stored version MUST be the same as before this feature.
- **FR-008**: The compose command MUST accept a time limit in whole seconds (1..604,800) and print the limit message
  and, separately, the remaining parts; its JSON answer MUST include the time stop record; it MUST end with the
  budget exit code (9) after a time stop.

### Key Entities

- **Part (window)**: one track over up to 8 bars inside one section, written in one stage.
- **Time stop record**: message, complete sections, last complete section, remaining parts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted stop, the draft holds 100% of the parts reported as written, and 0 of them are listed as
  remaining.
- **SC-002**: Written parts plus remaining parts plus parts with another outcome equal the song's parts: 0 missing,
  0 counted twice.
- **SC-003**: The limit message contains 0 part names or bar ranges.
- **SC-004**: Main's version is the same before and after in 100% of runs.
- **SC-005**: Without a limit, the result is byte-identical to the result before this feature.

## Assumptions

- The record's test name `backlog.cap_0228.ac02_time_stop_keeps_last_section` is used for the new check.
- "Generation" is the whole-song compose. The command line gets the time limit. The assistant tool (song.compose_draft)
  keeps its published input and output schemas unchanged and sets no time limit; offering one there changes a published
  tool contract and is left to a later id. Other generators have no time limit.
- Sections are complete only when all their parts in all stages are written; with stages run over the whole song, an
  early stop can leave no complete section while keeping every written part.

## Dependencies

MG-373 (shared budget and parallel batches), MG-060/MG-1237 (whole-song stages), MG-654 (compose command).
