# Feature Specification: What importers do with a stored provider profile reference (full-review residual near MG-483)

**Feature Branch**: `feat/r7-g005-privacy` (spec folder `specs/3308-mg-3308-full-review-residual-mg-483`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3308, full-review residual near MG-483. AC-1: Opaque ID storage does not guarantee
importer behavior. [covered codex-wave-009:235]" Started under owner decisions 311 and 323 (group R7-G005).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: What is the "unknown id" input of the matrix? → A: A well-formed reference whose id matches its own fields but
  names a provider not configured on this computer; every reader accepts it (reading is not resolving) and resolving it
  gives the missing-profile message.
- Q: Where does each matrix input sit for the provider choice and draft readers? → A: The input is the reference object
  itself, placed where each reader expects it (the list's member, the choice's `reference`, the draft's `provider`); the
  rest of the choice or draft is valid, so only the reference decides the outcome. An unknown key inside the reference
  is ignored by all three; unknown keys around it are the wrappers' own rules and not part of this matrix.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every reader treats a stored reference the same, fixed way (Priority: P1)

A musician's song records which provider was chosen as an opaque profile reference (id, kind, origin, model; no key).
MG-483 proved how the reference is built and stored; this story proves what each reader does when it reads one back:
the reference list reader, the stored provider choice reader and the new-song draft reader.

**Independent Test**: a matrix of seven inputs (valid, unknown id, tampered id, secret field name, secret text in a
field, wrong type, unknown extra key) through each of the three readers, each cell with one fixed outcome (accepted
with the same id, or refused with a named code).

**Acceptance Scenarios**:

1. **Given** a valid reference to a made-up provider, **When** each reader reads it, **Then** it is accepted and its id
   is byte-identical to the stored id.
2. **Given** a reference whose id does not match its fields, **When** read, **Then** it is refused with the id-mismatch
   code, and nothing is resolved from it.
3. **Given** a reference with a field named like a secret, or with key-like text in the model, **When** read, **Then**
   it is refused with the secret code and the refusal text does not repeat the secret-like value.
4. **Given** an unknown extra key inside the reference, **When** read, **Then** it is ignored and the reference is
   accepted unchanged.

---

### User Story 2 - A read reference never resolves to another profile (Priority: P1)

**Independent Test**: resolving each accepted reference against a registry either returns the profile with exactly
that id or the missing-profile message naming kind, origin and model; a registry holding a different profile of the
same kind never answers it. A planted resolver that matches by kind is caught by the same oracle.

**Acceptance Scenarios**:

1. **Given** a registry with the profile configured, **When** the reference is resolved, **Then** the same profile (same
   id) is returned.
2. **Given** a registry with only another profile of the same kind and a different model, **When** resolved, **Then**
   the missing-profile message is returned, naming the reference's kind, origin and model, and no profile.

---

### User Story 3 - A provider choice survives a portable archive to another computer (Priority: P2)

**Independent Test**: a song whose drafts hold a provider choice is exported to a portable archive and imported as a
new workspace; the provider choice text is byte-identical after the import, reads back to the same id, and resolves to
the missing-profile message on a registry without that profile.

### Edge Cases

- The built-in offline profile always resolves.
- A reference list with one bad member is refused as a whole (no partial import).
- A draft whose provider field is missing or not an object is refused by the draft reader with `composer.quickstart.field`
  before the reference is read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the three readers MUST give the fixed outcome of the matrix for each of the seven inputs.
- **FR-002**: An accepted reference MUST keep its id byte-identical.
- **FR-003**: A refusal for secret-like input MUST NOT repeat the secret-like value in its message.
- **FR-004**: Resolving an accepted reference MUST return the profile with exactly its id or the missing-profile message
  naming kind, origin and model; never another profile. A planted substituting resolver MUST be caught.
- **FR-005**: A provider choice stored in a song's drafts MUST come back byte-identical through a portable archive export
  and import as a new workspace, and resolve missing on a registry without the profile.
- **FR-006**: Only made-up providers and made-up hosts; no key, no network, no provider call.

### Key Entities

- **Profile reference**: id, kind, origin, model (MG-483).
- **Reader**: reference list reader, provider choice reader, new-song draft reader.

## Success Criteria *(mandatory)*

- **SC-001**: 21 of 21 matrix cells give their fixed outcome.
- **SC-002**: 0 substitutions; 1 of 1 planted substituting resolver caught.
- **SC-003**: The archived provider choice is byte-identical after import (1 of 1) and resolves missing.
- **SC-004**: 0 secret-like values in any refusal message.

## Assumptions

- MG-483's reference format and codes (`profile.id`, `profile.secret`, `profile.secret_field`, `profile.json`) are the
  contract; the provider choice reader wraps reference errors in its own code and keeps the message.
- The portable archive round trip uses the existing export and import of a workspace (MG-347/MG-1282); no product change
  is expected unless a reader disagrees with the matrix.
