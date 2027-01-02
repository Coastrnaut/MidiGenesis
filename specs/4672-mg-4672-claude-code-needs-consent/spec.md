# Feature Specification: Claude Code can't go online before its consent

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-4672: "Claude Code can't go online before its consent", with test rows for the private addresses 172.16/12 and for multicast addresses. Checked first: the program already does both. Only the test rows were missing.

## Clarifications

### Session 2027-01-01

Answered from the ledger's notes and the code; no person was asked.

- Q: May Claude Code go online while no network mode is chosen? → A: Yes, after its own consent. MG-4110 AC-3 and the owner's rule of 2026-12-13 decided it: opt-in, announced, consent before the first call. An unchosen mode doesn't stop it; the consent for each song does.
- Q: Is anything in the program changed? → A: No.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No call without consent (Priority: P1)

**Why this priority**: privacy.

**Independent Test**: the refusal `consent.required` before the program of Claude Code is started (src/ai/cli_send_guard.cpp).

**Acceptance Scenarios**:

1. **Given** no consent for this song, **When** something wants to send through Claude Code, **Then** it is refused and no program is started.

---

### User Story 2 - Private and multicast addresses are no online services (Priority: P2)

**Why this priority**: a request to such an address would reach another device in the person's network.

**Independent Test**: the address table of the network rules.

**Acceptance Scenarios**:

1. **Given** the first and last address of 172.16/12, the first and last multicast address and an IPv6 multicast address, **When** one is named as an online service, **Then** it is refused as a private address.
2. **Given** the public addresses just outside those ranges, **When** one is named, **Then** it is refused only because nobody allowed it.

### Edge Cases

- The other private ranges have had their rows since MG-139 and MG-4072.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Claude Code call MUST be refused before its start without the person's consent (built, MG-4110).
- **FR-002**: 172.16.0.0, 172.31.255.255, 224.0.0.1, 239.255.255.255 and ff02::1 MUST be refused as private addresses; 172.15.255.255, 172.32.0.0 and 223.255.255.255 as not allowed. Each has a test row.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All eight rows are in the test and pass.

## Assumptions

- Test-only change.
