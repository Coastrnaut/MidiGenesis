# Feature Specification: The connect test reads its practice key back first

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the test was changed before this revision of the spec)

**Input**: MG-5221: "The connect test reads its mock key back before the preflight." In gate run 20261226T193411Z the test passed only on its second try: the preflight said "all keys used up" right after the test had stored its practice key. Nobody could see whether the key store or the key rule was at fault. Acceptance (AC-1): the test reads its practice key back before the preflight, so a store fault is named as one.

## Clarifications

### Session 2027-01-01

3 questions. Answered with the default that is easiest to change back; no person was asked.

- Q: Does the test try again when the key isn't there? → A: No. It stops at once and names the store. A second try would hide the fault again.
- Q: Does a failure show what came back? → A: No, also not in part. It could be a key. The sentence says only that the text was another one.
- Q: Does the other test that stores a practice key get the same check? → A: Not in this feature. The ledger names only the preflight test; the other one is an open choice of the lead, listed in the tasks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A store fault is named as one (Priority: P1)

A developer reads a failed test run. When the practice key was lost in the store, the failure says so, and the developer doesn't search in the rule that chooses a key.

**Why this priority**: it is the whole feature. A wrong name sends the search in the wrong direction, and the rule that chooses a key guards money.

**Independent Test**: run the connect test alone: with a working store it passes; with a store that loses the key it ends with the sentence about the store.

**Acceptance Scenarios**:

1. **Given** the practice key was stored, **When** the store gives the same key back, **Then** the test goes on to the preflight and checks what it checked before.
2. **Given** the store reported success but gives back nothing, **When** the test looks, **Then** it fails before the preflight with a sentence that says that the store did not give the key back.
3. **Given** the store gives back another text, **When** the test looks, **Then** it fails before the preflight with a sentence that says that the store gave back another text.

### Edge Cases

- The store refuses to take the key: the test fails at the storing step, as before.
- The test fails at the new check: the practice key is removed from the store all the same.
- The sentence of a failure never shows a key or a part of one, not even of the practice key or of the other text that came back.
- The key is lost after the check, during the preflight: the test still fails with the preflight's own words. This feature doesn't cover that.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST read the practice key back right after storing it and before the first preflight.
- **FR-002**: When nothing or another text comes back, the test MUST fail there and name the store as the cause, with a different sentence for each of the two cases.
- **FR-003**: No failure sentence of this check may hold the key, a part of it or the text that came back.
- **FR-004**: The check MUST use only the made-up key and the practice store of the test. It MUST NOT open this computer's key store, and nothing may be sent.
- **FR-005**: No program code changes, and every check that the test made before MUST stay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A store that loses or changes the practice key gives a failure that names the store in 100% of the tries, and 0 preflights are started.
- **SC-002**: With a working store the test passes with the same results as before.
- **SC-003**: 0 characters of a key are in the sentences of the check.

## Assumptions

- Since MG-4831 the practice store is in memory only, so the fault of gate 8 is unlikely to come back; the check costs nothing.
- What caused the fault of gate 8 is not known, and this feature doesn't claim to mend it.
- A second test of the same file (the one for a key of another ring) also stores a practice key. It is not in the acceptance; it got the same check (ruling 660).
