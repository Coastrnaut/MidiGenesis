# Feature Specification: Research register check reads the feature ids from the ledger

**Feature Branch**: `feat/b1000-cleanup-b` (ledger id MG-3464)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger entry MG-3464: the check accepts feature ids up to a fixed limit, so a source that informs a later
feature (S1261 informs MG-1140) can't be registered.

## Background

Every source in the research register names the features it informs. The check of the register refuses feature ids it
doesn't know. It works out the last known id from a fixed number and an old map of one planning round, and the result is
MG-993. The ledger now holds 3,531 features up to MG-3537. A true entry for a later feature is therefore refused, and the
source for MG-1140 has waited outside the register because of it.

## Clarifications

### Session 2026-12-12

Autonomous run: each question was answered with the recommended option; the lead can reverse it.

- Q: Does the state of a feature (pending, passed, blocked) matter? → A: No. Every id of the ledger counts, because a
  source is usually registered while its feature is still open.
- Q: What happens to the environment variable that points the check at another map of the old planning round? → A: It goes
  with the map. Nothing sets it for this check.
- Q: Which ledger is used when the check is pointed at another register file? → A: The ledger of the repository root, the
  same as without that option.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A source can name any feature of the ledger (Priority: P1)

An engineer adds a source that informs a recent feature. The check accepts it because the ledger holds that feature.

**Why this priority**: it is the fault that blocks real entries.

**Independent Test**: give a source the feature MG-1140, with the matching line in the feature map; the check passes.

**Acceptance Scenarios**:

1. **Given** a source that names MG-1140 and a feature map line that names the source, **When** the check runs, **Then** it passes.
2. **Given** a feature that is added to the ledger later, **When** a source names it, **Then** the check accepts it
   without any change to the check.

### User Story 2 - A wrong id is still refused (Priority: P1)

**Why this priority**: refusing unknown ids is what the rule is for.

**Independent Test**: use an id after the last one, an id in a gap of the ledger, and an id before MG-137.

**Acceptance Scenarios**:

1. **Given** an id after the last one in the ledger, **When** a source or the feature map names it, **Then** the check
   fails and names the id.
2. **Given** MG-995, which lies between two ids of the ledger but isn't in it, **When** a source names it, **Then** the check
   fails and names the id.
3. **Given** MG-136, **When** a source names it, **Then** the check fails as before.

### User Story 3 - The present register gives the same verdict (Priority: P2)

**Why this priority**: the change must not alter what is already settled.

**Independent Test**: run the check on the committed register before and after.

**Acceptance Scenarios**:

1. **Given** the committed register, **When** the check runs, **Then** it passes with the same summary lines as before.

### Edge Cases

- The ledger is missing or can't be read: the check stops as "input can't be read" and names the ledger; it never passes.
- The ledger can be read but holds no feature from MG-137 on: treated the same way, so that a damaged ledger doesn't turn
  into hundreds of misleading lines.
- The register is ahead of the ledger, because a branch was merged without its ledger entries: the check fails and names
  the missing ids. That is wanted; the ledger has to come with the register.
- A value that isn't a text, or is written differently (`MG-01140`): refused as unknown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The allowed feature ids MUST be exactly the ids in the ledger of the repository root from MG-137 on,
  whatever the state of the feature.
- **FR-002**: No last id and no size of a planning round may be written into the check for this purpose, and the
  check MUST NOT read the old map of the planning round any more.
- **FR-003**: An id that isn't allowed MUST fail the check, in a source as well as in the feature map, and the message
  MUST name the id and say that it isn't in the ledger.
- **FR-004**: A missing, unreadable or empty ledger MUST end the check with the result for unreadable input, and the
  message MUST name the ledger file.
- **FR-005**: The rule that each of the 165 features MG-137 to MG-301 needs a source or a stated reason MUST stay. Later
  features are checked only when they have a line in the feature map, as before.
- **FR-006**: The committed register MUST give the same verdict and the same summary as before.
- **FR-007**: The self-test MUST hold a case for MG-1140 accepted, for an id after the last one, for an id in a gap,
  and for a missing ledger.

### Key Entities

- **Ledger**: the list of all features with their ids; the only source of allowed ids.
- **Source**: one entry of the research register, with the ids of the features it informs.
- **Feature map**: one line per feature with its sources or the reason why it has none.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A source for MG-1140 is accepted; today it is refused.
- **SC-002**: 3 of 3 kinds of unknown id (after the last, in a gap, before MG-137) are refused by name.
- **SC-003**: All 443 features named today by a source and all 474 lines of the feature map stay accepted.
- **SC-004**: Adding a feature to the ledger needs no change to the check.

## Assumptions

- The 165 features of the second planning round are a closed set, so their first and last id may stay in the check; they
  say what must be covered, not what is allowed.
- Adding source S1261 itself belongs to MG-1140 (its task T010) and isn't part of this feature.
- The tests are written and compiled now; they run in the one full test run at 1,000 features.
