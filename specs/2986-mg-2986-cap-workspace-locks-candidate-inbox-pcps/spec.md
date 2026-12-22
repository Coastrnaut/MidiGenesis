# Feature Specification: Provider alternate kept in the candidate inbox (MG-2986)

**Feature Branch**: `feat/r7-g029-song`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2986, capability workspace-locks: candidate inbox. Source CX013-0271: the candidate browser could keep
the provider alternate when the route kept a native fallback, and the person can cross-check which candidate was
merged. Acceptance: the provider alternate is retained and auditionable; a planted run where it is not is rejected.

## Clarifications

### Session 2026-12-22

- Q: How does the journal know the main result came from the native fallback: from a mark on the landing itself, or from a key the caller puts in its provenance? → A: From a mark on the landing (a native-fallback flag); the journal itself writes the `source` keys, and a caller-written `source`, `alternate` or `alternate_of` key is refused.
- Q: Where is the link between the pair stored: in each candidate's provenance, or in a new stored column? → A: In each candidate's provenance (existing field, no stored schema change), plus the landing event names the alternate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Both answers wait in the inbox (Priority: P1)

A role task's route fell back to the native (offline) generator, but the provider's own answer is still kept. When the
result lands, the person's inbox shows two pending proposals for the same attempt: the fallback result and the provider
alternate. Each says where it came from and names the other. Either one can be opened and played.

**Why this priority**: it is the acceptance: the provider's answer must not be lost when the fallback is used.

**Independent Test**: land one result with an alternate; the inbox lists two pending proposals, both open to a complete
playable version, each naming the other and its source.

**Acceptance Scenarios**:

1. **Given** a dispatched attempt, **When** its result lands with a provider alternate, **Then** two candidates and two
   pending proposals are stored in one step, marked `native_fallback` and `provider`, each naming the other.
2. **Given** the two proposals, **When** either is opened, **Then** its complete proposed version is returned and can be
   played.
3. **Given** the two proposals, **When** the person approves one, **Then** only that one is applied and the other stays
   pending (it can still be auditioned, or rejected later).

---

### User Story 2 - The alternate is checked like any result (Priority: P2)

The provider alternate goes through the same checks as the main result. An alternate that changes locked material or
is based on another version is refused, and nothing of that landing is stored.

**Why this priority**: an alternate must never bypass the lock and stale-version rules.

**Independent Test**: land a result whose alternate changes a locked note; the landing is refused and neither candidate
is stored; the attempt is still waiting for its result.

**Acceptance Scenarios**:

1. **Given** an alternate that changes a locked note, **When** the result lands, **Then** it is refused with the
   journal's invalid-result code and no candidate is stored.
2. **Given** a landing without an alternate, **When** it is stored, **Then** it is stored exactly as before this feature
   (one candidate, one proposal, the same event and fields).

### Edge Cases

- An alternate without a fallback main result is refused: the alternate exists only beside a native fallback.
- An alternate identical to the main result is still kept (the person sees both carry the same version).
- The alternate's own provenance must fit the existing provenance size limit after the link is added; otherwise refused.
- A landing marked native fallback without an alternate gets only `source: native_fallback` on its candidate.
- A caller that already sets the link keys in its provenance is refused (the journal writes the links itself).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A landing MAY carry one provider alternate (a complete proposed version and its provenance) only when the
  landing is marked as a native fallback (a flag on the landing); otherwise it MUST be refused. A caller-written
  `source`, `alternate` or `alternate_of` provenance key MUST be refused.
- **FR-002**: With an alternate, the journal MUST store, in one transaction, two candidates and two pending proposals of
  the same attempt; the main candidate's provenance gets `source: native_fallback` and `alternate: <alternate id>`,
  the alternate's gets `source: provider` and `alternate_of: <main id>`.
- **FR-003**: The alternate MUST pass every check the main result passes (a valid complete version, the base's locks
  unchanged, locked material unchanged, heard-as-before); any failure refuses the whole landing with nothing stored.
- **FR-004**: Both proposals MUST open to their complete proposed version (auditionable), and the landing event MUST name
  the alternate candidate and proposal.
- **FR-005**: Approving one of the pair MUST NOT apply or change the other.
- **FR-006**: A landing without an alternate MUST be stored exactly as before (no new keys, same event payload).
- **FR-007**: Test `backlog.mg2986.ac01_provider_alternate_kept` MUST pass and MUST fail under a planted fault (the
  alternate is dropped).

### Key Entities

- **Provider alternate**: the provider's own proposed version and provenance, kept beside a native fallback result.
- **Alternate link**: the provenance keys `source`, `alternate` and `alternate_of` that tie the pair together.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One landing with an alternate gives exactly 2 pending proposals, both opening to a playable version.
- **SC-002**: A lock-changing alternate stores 0 candidates; the attempt can still receive a later result.
- **SC-003**: After approving the fallback, the alternate is still pending and opens unchanged.
- **SC-004**: The planted fault (the alternate dropped) is caught by the test.

## Assumptions

- The role route that performs the fallback (and decides to keep the provider answer) is wired in a follow-up split in
  the roles area; this feature gives the journal the means to keep both.
- Showing the pair side by side in the studio inbox window is a studio follow-up (slot 8 area).
- No provider call, no network, no metric registry rows; Qt-free workspace core; no stored schema change.
