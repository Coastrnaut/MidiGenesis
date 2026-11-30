# Feature Specification: MG-320 Canonical revision envelope

**Feature Branch**: `worktree-agent-abdf3ed4e67dba437` (spec directory `320-mg-320-canonical-revision-envelope`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-320 Canonical revision envelope: Store canonical Composition, MGL AST or explicit detached-plan state, constraints and locks in one version. Acceptance: Independent canonical hash and invariant tests; no silent recompilation. In mg_core: Composition + MGL AST or explicit detached-plan state + constraints + locks + stable IDs + sequence; canonical serialization and an independent canonical hash (SHA-256 via the existing core hashing). Reuse existing orchestration/state.h, transaction and footprint logic; do not write a new music compiler."

**Sequencing divergence**: Executed after MG-319 and ahead of the research phase MG-302..MG-316 (autocreator.md
section 7). No dependency on MG-302..MG-316 outputs. Design basis: ADR R3-0001, section "Commit path".

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Is the workspace sequence part of the content fingerprint? → A: No. The fingerprint covers content only (score
  with stable IDs, plan state and plan, constraints, locks); the revision token pairs it with the sequence, so equal
  content can be recognised while revisions stay distinct.
- Q: What does a detached version keep of the plan? → A: The last attached plan AST, as a reference (its hash stays in
  the version), plus the reason; only an explicit attach with a caller-compiled score makes it attached again.
- Q: Does a second manual edit of a detached version change its reason? → A: No; the original reason is kept (the
  reason documents why the plan stopped describing the music).
- Q: Which lock rule applies to manual edits? → A: The existing orchestration lock invariant: any change to a locked
  track, note, chord or section is refused; lock changes themselves are a separate (later) operation.
- Q: How is the hash shown to be "independent"? → A: A Python oracle recomputes every stored component name with an
  independent SHA-256 implementation (hashlib), and the core SHA-256 is checked against the FIPS 180-4 "abc" digest.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One version captures everything that defines the song (Priority: P1)

When a version of a song is saved, its notes (with their stable identities), its musical plan (or the fact that the
plan no longer describes the notes), its intent constraints and its locks are captured together and named by one
content fingerprint. Two versions with the same content get the same fingerprint; any musical difference changes it.

**Why this priority**: The revision token used for stale-update refusal (compare-and-commit) must cover score, plan,
constraints, locks and stable IDs, otherwise an edit could slip past the check.

**Independent Test**: Build a version, encode it twice (identical bytes and fingerprint), decode and re-encode (same
fingerprint), change one component at a time and see exactly that component's fingerprint and the version
fingerprint change; an independent hash implementation recomputes every fingerprint from the stored bytes.

**Acceptance Scenarios**:

1. **Given** a version, **When** encoded twice, **Then** the bytes and fingerprint are identical.
2. **Given** a stored version, **When** decoded and re-encoded, **Then** the fingerprint is unchanged.
3. **Given** a change to notes, stable IDs, constraints or locks, **When** encoded, **Then** the fingerprint changes.
4. **Given** the stored component bytes, **When** an independent SHA-256 recomputes them, **Then** every name matches.

---

### User Story 2 - My hand edits are never silently undone by the plan (Priority: P1)

A musician hand-edits a note that the MGL plan cannot express. The new version keeps the edited notes exactly and
marks the plan as detached with a reason, instead of recompiling the plan and discarding the edit. Re-attaching a plan
is an explicit step with a score that the caller compiled.

**Independent Test**: Attach a compiled plan, apply a manual edit, verify the stored score equals the edited score byte
for byte, the plan state is detached with the reason, the plan is kept for reference, and that edits of locked notes
are refused.

**Acceptance Scenarios**:

1. **Given** an attached plan, **When** a manual edit is applied, **Then** the score equals the edit exactly and the
   plan state is detached with the given reason.
2. **Given** a locked note, **When** a manual edit changes it, **Then** the edit is refused.
3. **Given** a detached version, **When** a plan with its compiled score is attached explicitly, **Then** the version
   is attached again.

---

### User Story 3 - Equal content committed twice is still two revisions (Priority: P2)

The revision token adds the workspace sequence to the fingerprint, so reverting to an earlier content and committing
again never compares equal to the old revision (no ABA confusion).

**Acceptance Scenarios**:

1. **Given** one content at sequences 5 and 6, **When** tokens are compared, **Then** they differ while their
   fingerprints are equal; tokens print and parse back exactly; malformed tokens are refused.

### Edge Cases

- A stored component is missing, altered or not in canonical form: decoding refuses with a typed error.
- Constraints given in any order produce the same fingerprint (stored sorted); duplicates or invalid constraints are
  refused.
- A lock summary that disagrees with the score's lock flags is refused.
- Duplicate or zero note IDs, or IDs not below the next free ID, are refused.
- The unsaved MGL editor draft is not part of a version (separate draft blobs).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A revision envelope MUST contain: the score (with stable note/track IDs and next free ID), the plan state
  (none, attached, detached), the plan AST when attached or detached, a detach reason (1..2000 bytes) exactly when
  detached, the intent constraints sorted by id, and the lock summary derived from the score.
- **FR-002**: Each component MUST have canonical bytes (the core's deterministic JSON) and a content hash of type
  header plus bytes (SHA-256); the envelope object MUST name the component hashes, and its own content hash is the
  version fingerprint.
- **FR-003**: Encoding MUST be deterministic; decoding MUST verify every component hash, reload the components through
  the existing validated loaders and re-encode to the identical envelope bytes.
- **FR-004**: Invariants MUST be checked on construction, encode and decode with typed `ws.envelope.*` errors
  (plan-state consistency, detach reason, constraint order/validity via the existing orchestration validator, lock
  summary equality via the existing lock-summary logic, score validation, stable ID uniqueness and range).
- **FR-005**: The revision token MUST be `w1-<sequence>-<fingerprint>` with sequence >= 1, printed and parsed exactly.
- **FR-006**: A manual edit MUST keep the edited score exactly, refuse changes to locked material (existing lock
  invariant), and turn an attached plan into a detached plan with the reason; it MUST NOT compile MGL.
- **FR-007**: Attaching a plan MUST be explicit and take the caller's compiled project; constraint edits MUST leave
  score and plan unchanged.
- **FR-008**: A golden fingerprint for a fixed hand-built version MUST be pinned in tests; an independent hash oracle
  (separate SHA-256 implementation) MUST verify the stored component names.
- **FR-009**: The envelope MUST be Qt-free, network-free and I/O-free, and build in the core-only preset.

### Key Entities

Revision envelope, component blob (kind, bytes, hash), encoded envelope, revision token, plan state.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of single-component changes alter exactly that component's hash and the fingerprint; 0 hash
  changes for constraint reordering.
- **SC-002**: Decode/re-encode fixpoint holds for none, attached and detached versions.
- **SC-003**: The independent oracle matches 100% of component names; the golden fingerprint is stable.
- **SC-004**: 0 recompilations: a manual edit's stored score equals the edit byte for byte.

## Assumptions

- Canonical JSON is the core serializer (sorted keys, no whitespace); RFC 8785 is a reference, not claimed.
- Patch-based detachment (storing exact patches) is optional per autocreator.md; this feature stores the edited score
  itself, which is exact.
- Persisting envelopes in the database is MG-321/MG-323 scope.
