# Feature Specification: Key, tempo and metre findings staged as parse or realisation

**Feature Branch**: `feat/r7-g096-studio-cli`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-03b (pg RR08-0020, RR21-0007, CX007-0025, CX007-0249, CX015-0058, CX015-0154, CX015-0230, CX015-0480, CX016-0004, CX016-0038, CX016-0181): each ask amends MG-1054 with a parse/realisation staging and a coincidental-default label. Source: docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b. MG-1054 has passed; its spec folder is not edited. This feature adds the staging beside its findings.

## Clarifications

### Session 2026-12-22

- Q: When do two keys count as the same? → A: Same tonic pitch class and same mode; a relative major or minor is a mismatch (recommended default).
- Q: What happens when the notes give no clear key (MG-1054 reports ambiguous or not estimable)? → A: The realisation stage is not estimable: no realisation finding, and the property is not labelled honoured or coincidental default (recommended default).
- Q: Where does the staged result appear? → A: As its own read-only result beside MG-1054's findings (one verdict per property with its staged findings and a one-line text); MG-1054's output is untouched and no command or schema changes in this feature (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A wrong key read from the brief is a parse-stage finding (Priority: P1)

A musician asked for a song "in D minor" and got F major. They want to know whether the brief was misread (the plan
already says F major) or whether the plan was right and the notes went elsewhere.

**Why this priority**: The two causes need different fixes (the brief reader against the generator); one combined finding hides which.

**Independent Test**: Brief key D minor, plan key F major, notes in F major: exactly one key finding, stage parse.

**Acceptance Scenarios**:

1. **Given** a brief stating D minor and a plan header of F major, **When** the staged findings are made, **Then** there is one parse-stage key finding naming D minor asked and F major planned, located at the plan header.
2. **Given** the same case, **When** a reporter labels it realisation-stage, **Then** the check rejects it.

---

### User Story 2 - A plan the notes did not follow is a realisation-stage finding (Priority: P1)

**Why this priority**: It tells the musician the brief was read correctly and the notes went wrong.

**Independent Test**: Brief and plan D minor, notes estimate F major: one realisation-stage key finding; no parse-stage one.

**Acceptance Scenarios**:

1. **Given** a plan of D minor whose notes estimate F major, **When** the staged findings are made, **Then** there is one realisation-stage key finding located song-wide, with the notes as evidence.
2. **Given** the same case, **When** a reporter gives no finding or a parse-stage one, **Then** the check rejects it.
3. **Given** tempo or metre instead of key (plan 120 BPM, song 100; plan 3/4, song 4/4), **When** the staged findings are made, **Then** each mismatch is staged the same way.

---

### User Story 3 - An unstated value matched by a default is a coincidence, not honoured (Priority: P1)

**Why this priority**: A preset default that happens to match the notes must not be reported as the brief honoured.

**Independent Test**: Brief with no key, preset default C major in the plan, notes in C major: key unknown, label "coincidental default".

**Acceptance Scenarios**:

1. **Given** a brief with no key, a plan key C major from the preset default and notes in C major, **When** the staged findings are made, **Then** the key is unknown from the brief and labelled "coincidental default".
2. **Given** the same case, **When** a reporter says the key was honoured, **Then** the check rejects it.

### Edge Cases

- Brief, plan and notes all agree: no mismatch finding; the key is honoured (stated in the brief).
- Brief and plan disagree and the notes follow neither: one parse-stage and one realisation-stage finding.
- The notes give no key (too few notes, or a tie): the realisation stage is not estimable, not a mismatch, and the property is labelled not estimable (neither honoured nor coincidental default).
- Unstated value, plan default and notes disagree: unknown from the brief; a realisation-stage finding between plan and notes; no coincidental-default label.
- Tempo and metre use MG-1054's rules: the brief and the plan agree within 0.5 BPM (tempo) or exactly (metre), and the realised song is checked on every tempo and metre event, one realisation finding per differing event.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each of key, tempo and metre the system MUST compare three values separately: the brief's, the plan header's and the realised song's.
- **FR-002**: A brief value that differs from the plan header MUST give one parse-stage finding located at the plan header, naming the asked and the planned value.
- **FR-003**: A plan value that differs from the realised song MUST give one realisation-stage finding located in the song, naming the planned and the realised value, with notes (key) or the event map (tempo, metre) as evidence; the key of the song is read from the notes only, as MG-1054 does.
- **FR-004**: A value the brief does not state MUST be unknown from the brief; when the plan's value then matches the song it MUST carry the label "coincidental default", never "honoured".
- **FR-005**: A value the brief states that the plan and the song both match MUST be labelled honoured.
- **FR-006**: MG-1054's existing findings and their output MUST stay unchanged; the staging is an addition beside them.
- **FR-007**: The comparison MUST be read-only and offline and never contact a provider.

### Key Entities

- **Staged finding**: property (key, tempo, metre), stage (parse or realisation), asked or planned value, actual value, location, evidence.
- **Property verdict**: per property, the label honoured, coincidental default, unknown, mismatched or not estimable, with its staged findings and a one-line text. Keys match on tonic pitch class and mode.

## Success Criteria *(mandatory)*

- **SC-001**: The three draft fixtures give exactly the stated stage and label, and each failing reporter (wrong stage, no finding, honoured) is rejected.
- **SC-002**: MG-1054's findings checks pass unchanged.

## Assumptions

- The plan header is the plan's key, tempo and metre; a plan value from a preset default is not marked in the plan, so "default" is decided by the brief stating nothing.
- The key estimate and its ties come from MG-1054's notes-only verdict.
- Other constructs (sections, roles) are out of scope (DRAFT-03a).
